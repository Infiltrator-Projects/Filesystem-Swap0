/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <infiltratr/filesystem_module_v2.h>
#include <infiltratr/filesystem_media_v2.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <sys/random.h>
#include <errno.h>
extern const IfsFsModuleApiV2 *infiltrator_filesystem_api_v2(void);
#define CHECK(x) do { if (!(x)) { fprintf(stderr, \
    "check failed at %s:%d: %s\n",__FILE__,__LINE__,#x);exit(1); } } while(0)
static int rd(void *ctx,uint64_t at,void *p,uint32_t n)
{ return pread(*(int *)ctx,p,n,(off_t)at)==(ssize_t)n ? 0 : -1; }
static unsigned writes,fail_write;
static int wr(void *ctx,uint64_t at,const void *p,uint32_t n)
{
    if (fail_write && ++writes==fail_write) return -1;
    return pwrite(*(int *)ctx,p,n,(off_t)at)==(ssize_t)n ? 0 : -1;
}
static int flush_fd(void *ctx) { return fsync(*(int *)ctx); }
static void *allocate(void *ctx,size_t n) { (void)ctx; return malloc(n); }
static void release(void *ctx,void *p) { (void)ctx; free(p); }
int main(int argc, char **argv)
{
    const IfsFsModuleApiV2 *api=infiltrator_filesystem_api_v2();
    const IfsFsCoreOpsV2 *core;
    const IfsFsVolumeOpsV2 *volume;
    IfsFsHostRuntimeV2 host={0};
    char path[]="/tmp/ifs-swap-v2.XXXXXX";
    uint32_t variant=0u;
    uint8_t before[4096]={0},after[4096]={0};
    int fd;
    CHECK(ifs_fs_api_v2_valid(api,"swap0"));
    CHECK(api->group_mask==(IFS_FS_GROUP_BIT(IFS_FS_GROUP_CORE) |
                            IFS_FS_GROUP_BIT(IFS_FS_GROUP_VOLUME) |
                            IFS_FS_GROUP_BIT(IFS_FS_GROUP_FORMAT_PROFILE)));
    const IfsFsFormatProfileOpsV2 *profile=(const IfsFsFormatProfileOpsV2 *)
        ifs_fs_group_v2(api,IFS_FS_GROUP_FORMAT_PROFILE);
    IfsFsFormatProfileV2 defaults={.structure_bytes=sizeof(defaults)};
    CHECK(profile && profile->get_default &&
          profile->get_default(NULL)==IFS_FS_INVALID);
    CHECK(profile->get_default(&defaults)==IFS_FS_OK &&
          ifs_fs_format_profile_v2_valid(&defaults));
    CHECK(defaults.format_variant==UINT32_C(0x80001000) && defaults.probe_variant==defaults.format_variant &&
          defaults.layout==IFS_FS_LAYOUT_NO_NAMESPACE &&
          defaults.exact_block_bytes==4096u &&
          !(defaults.flags&IFS_FS_FORMAT_ACCEPTS_LABEL));
    core=(const IfsFsCoreOpsV2 *)ifs_fs_group_v2(api,IFS_FS_GROUP_CORE);
    volume=(const IfsFsVolumeOpsV2 *)ifs_fs_group_v2(api,IFS_FS_GROUP_VOLUME);
    CHECK(core && volume && core->probe && volume->format);
    /* This is not a bootable volume: no mount, namespace or file callbacks. */
    CHECK(api->runtime_profiles == (IFS_FS_PROFILE_HOSTED | IFS_FS_PROFILE_FREESTANDING | IFS_FS_PROFILE_FIRMWARE));
    CHECK(core->header.capabilities == IFS_FS_CORE_PROBE);
    CHECK(!core->mount && !core->unmount && !core->stat &&
          !core->directory_entry && !core->read && !core->write);
    CHECK(volume->header.capabilities==IFS_FS_VOLUME_FORMAT);
    fd=mkstemp(path); CHECK(fd>=0);
    CHECK(unlink(path)==0); CHECK(ftruncate(fd,16*4096)==0);
    host.abi_version=IFS_FS_HOST_ABI_V2;
    host.structure_bytes=sizeof(host);
    host.capabilities=IFS_FS_HOST_READ_ONLY;
    host.volume_bytes=16u*4096u;
    host.logical_sector_bytes=512u;
    host.physical_sector_bytes=4096u;
    host.maximum_transfer_bytes=4096u;
    host.context=&fd;
    host.read_at=rd;
    host.allocate=allocate;
    host.release=release;
    CHECK(ifs_fs_host_v2_valid(&host));
    {
        IfsFsHostRuntimeV2 invalid_host=host;
        invalid_host.abi_version=1u;
        variant=UINT32_MAX;
        CHECK(core->probe(&invalid_host,&variant)==IFS_FS_INVALID && variant==0u);
    }
    variant=UINT32_MAX;
    CHECK(core->probe(&host,&variant)==IFS_FS_NOT_FOUND && variant==0u);
    CHECK(volume->format(&host,UINT32_C(0x80001000),"",0u)==IFS_FS_ACCESS);
    host.capabilities=IFS_FS_HOST_EXCLUSIVE|IFS_FS_HOST_DURABLE;
    host.write_at=wr; host.flush=flush_fd;
    CHECK(ifs_fs_host_v2_valid(&host));
    CHECK(volume->format(&host,4096,"",0u)==IFS_FS_UNSUPPORTED);
    CHECK(pwrite(fd,"SWAPSPACE2",10,4096-10)==10);
    CHECK(core->probe(&host,&variant)==IFS_FS_NOT_FOUND);
    const uint32_t sizes[]={65536u,32768u,16384u,8192u,4096u};
    /* The unmodified first page came from util-linux 2.12r for amd64.
     * Keep the remaining image sparse, as it was when the oracle wrote it. */
    CHECK(argc==2);
    int foreign=open(argv[1],O_RDONLY);
    CHECK(foreign>=0 && read(foreign,before,sizeof(before))==(ssize_t)sizeof(before));
    CHECK(close(foreign)==0 && ftruncate(fd,0)==0 && ftruncate(fd,1048576)==0);
    CHECK(pwrite(fd,before,sizeof(before),0)==(ssize_t)sizeof(before));
    host.volume_bytes=1048576;
    host.random_bytes=NULL;
    const uint32_t legacy=UINT32_C(0x80000000);
    /* Multiple word layouts fit this historical bitmap. A probe must
     * preserve ambiguity. Only the independent producer record identifies
     * the original little-endian layout. Never edit an unqualified bitmap. */
    const uint32_t ambiguous=UINT32_C(0x08000000);
    const IfsFsVolumeMediaOpsV2 *history=ifs_fs_volume_media_v2(api);
    CHECK(history && history->inspect && history->retire);
    for (uint32_t sector=512;sector<=4096;sector*=2) {
        host.logical_sector_bytes=sector;
        CHECK(core->probe(&host,&variant)==IFS_FS_OK && variant==(legacy|ambiguous|4096u));
        IfsFsMediaInfoV2 state={.structure_bytes=sizeof(state)};
        IfsFsMediaTargetV2 guessed={&host,variant};
        CHECK(history->inspect(&guessed,&state)==IFS_FS_UNSUPPORTED);
        CHECK(history->retire(&guessed,4096u,4096u)==IFS_FS_UNSUPPORTED);
        CHECK(pread(fd,after,sizeof(after),0)==(ssize_t)sizeof(after));
        CHECK(!memcmp(after,before,sizeof(after)));
        IfsFsMediaTargetV2 known={&host,legacy|4096u};
        CHECK(history->inspect(&known,&state)==IFS_FS_OK);
        CHECK(state.unit_bytes==4096u && state.managed_bytes==224u*4096u);
    }
    CHECK(volume->format(&host,legacy|4096u,"NO_LABEL",0u)==IFS_FS_UNSUPPORTED);
    CHECK(pread(fd,after,sizeof(after),0)==(ssize_t)sizeof(after));
    CHECK(!memcmp(after,before,sizeof(after)));
    for (unsigned i=0;i<sizeof(sizes)/sizeof(sizes[0]);++i) {
        uint8_t header[65536];
        const uint32_t page=sizes[i];
        CHECK(volume->format(&host,legacy|page,"",0u)==IFS_FS_OK);
        CHECK(core->probe(&host,&variant)==IFS_FS_OK && variant==(legacy|page));
        CHECK(pread(fd,header,page,0)==(ssize_t)page);
        CHECK(!memcmp(header+page-10u,"SWAP-SPACE",10));
        uint32_t usable=0;
        for (uint32_t bit=0;bit<(page-10u)*8u;++bit) {
            const int set=(header[bit/8u]>>(bit%8u))&1u;
            CHECK(set==(bit>0u && bit<host.volume_bytes/page));
            usable+=(uint32_t)set;
        }
        CHECK(usable+1==host.volume_bytes/page);
    }
    uint8_t invalid=0xff;
    CHECK(pwrite(fd,&invalid,1,0)==1 && core->probe(&host,&variant)==IFS_FS_CORRUPT);
    invalid=0xfe;
    CHECK(pwrite(fd,&invalid,1,0)==1);
    invalid=1;
    CHECK(pwrite(fd,&invalid,1,32)==1 && core->probe(&host,&variant)==IFS_FS_CORRUPT);
    invalid=0;
    CHECK(pwrite(fd,&invalid,1,32)==1 && core->probe(&host,&variant)==IFS_FS_OK);
    host.volume_bytes=((uint64_t)(4096u-10u)*8u+1u)*4096u;
    CHECK(volume->format(&host,legacy|4096u,"",0u)==IFS_FS_UNSUPPORTED);
    host.volume_bytes=1048576u;
    CHECK(close(fd)==0);
    return 0;
}
