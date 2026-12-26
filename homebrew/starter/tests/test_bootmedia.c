#include "../src/bootmedia.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Boot-media layout checker: pure logic over in-memory listings.
 * Sizes are realistic (kernel/initrd in MiB, text files in bytes);
 * cmdline/vram text lengths must not exceed the listed file size. */
#define MIB (1024ULL * 1024ULL)

static const char *good_cmdline =
 "root=LABEL=ubuntu2604 rootwait console=tty0\n";
static const char *good_vram = "0x20000000\n";

static bootmedia_entry_t good_set[4];
static void make_good_set(void){
 good_set[0]=(bootmedia_entry_t){BOOTMEDIA_KERNEL_NAME,12*MIB,NULL};
 good_set[1]=(bootmedia_entry_t){BOOTMEDIA_INITRD_NAME,40*MIB,NULL};
 good_set[2]=(bootmedia_entry_t){BOOTMEDIA_CMDLINE_NAME,
   (unsigned long long)strlen(good_cmdline),good_cmdline};
 good_set[3]=(bootmedia_entry_t){BOOTMEDIA_VRAM_NAME,
   (unsigned long long)strlen(good_vram),good_vram};
}

int main(void){
 bootmedia_report_t r;
 make_good_set();

 /* positive: documented four-file layout, exact names */
 assert(bootmedia_check(good_set,4,NULL,&r)==0);
 assert(r.issues==0&&r.error_count==0&&r.warning_count==0);
 assert(r.has_kernel&&r.has_initrd&&r.has_cmdline&&r.has_vram);
 assert(r.kernel_bytes==12*MIB&&r.initrd_bytes==40*MIB);
 assert(r.vram_bytes==BOOTMEDIA_DEFAULT_VRAM_BYTES&&!r.vram_is_default);
 assert(strcmp(r.root_label,"ubuntu2604")==0&&r.cmdline_tokens==3);
 assert(r.total_bytes==52*MIB+r.cmdline_bytes+r.vram_file_bytes);
 char buf[256];
 assert(bootmedia_format_report(&r,buf,sizeof buf)>0);
 assert(strstr(buf,"bootmedia: ok")&&strstr(buf,"root=LABEL=ubuntu2604"));
 assert(bootmedia_format_report(&r,buf,8)==-1);
 assert(bootmedia_format_report(NULL,buf,sizeof buf)==-1);

 /* paths from any OS listing match by final component */
 bootmedia_entry_t paths[4]={
  {"boot/bzImage",12*MIB,NULL},
  {"D:\\boot\\initrd.img",40*MIB,NULL},
  {"./cmdline.txt",(unsigned long long)strlen(good_cmdline),good_cmdline},
  {"vram.txt",(unsigned long long)strlen(good_vram),good_vram}};
 assert(bootmedia_check(paths,4,NULL,&r)==0&&r.issues==0);

 /* missing text files: warning by default (loader defaults),
    error in strict exactly-four-files mode, vram default reported */
 assert(bootmedia_check(good_set,2,NULL,&r)==0);
 assert(r.warning_count==2&&r.error_count==0);
 assert(r.issues&(BOOTMEDIA_ISSUE_MISSING_CMDLINE|
                  BOOTMEDIA_ISSUE_MISSING_VRAM));
 assert(r.vram_bytes==BOOTMEDIA_DEFAULT_VRAM_BYTES&&r.vram_is_default);
 bootmedia_options_t strict={0,1};
 assert(bootmedia_check(good_set,2,&strict,&r)==1);
 assert(r.error_count==2&&r.warning_count==0);
 assert(bootmedia_check(good_set,4,&strict,&r)==0);

 /* negative: missing / empty / truncated required files */
 bootmedia_entry_t no_kernel[3]={good_set[1],good_set[2],good_set[3]};
 assert(bootmedia_check(no_kernel,3,NULL,&r)==1);
 assert(r.issues&BOOTMEDIA_ISSUE_MISSING_KERNEL);
 assert(bootmedia_check(NULL,0,NULL,&r)==1);
 assert((r.issues&BOOTMEDIA_ISSUE_MISSING_KERNEL)&&
        (r.issues&BOOTMEDIA_ISSUE_MISSING_INITRD));
 assert(bootmedia_check(NULL,1,NULL,&r)==-1); /* invalid args */
 bootmedia_entry_t empty_kernel[4];
 memcpy(empty_kernel,good_set,sizeof empty_kernel);
 empty_kernel[0].size=0;
 assert(bootmedia_check(empty_kernel,4,NULL,&r)==1);
 assert(r.issues&BOOTMEDIA_ISSUE_EMPTY_FILE);
 bootmedia_entry_t tiny[4];
 memcpy(tiny,good_set,sizeof tiny);
 tiny[0].size=100; /* truncated/wrong kernel */
 assert(bootmedia_check(tiny,4,NULL,&r)==1);
 assert(r.issues&BOOTMEDIA_ISSUE_FILE_TOO_SMALL);
 memcpy(tiny,good_set,sizeof tiny);
 tiny[1].size=100;
 assert(bootmedia_check(tiny,4,NULL,&r)==1);
 assert(r.issues&BOOTMEDIA_ISSUE_FILE_TOO_SMALL);

 /* oversize: past FAT32 per-file limit, and past the partition */
 memcpy(tiny,good_set,sizeof tiny);
 tiny[1].size=BOOTMEDIA_FAT32_MAX_FILE_BYTES+1;
 assert(bootmedia_check(tiny,4,NULL,&r)==1);
 assert(r.issues&BOOTMEDIA_ISSUE_FILE_TOO_LARGE);
 memcpy(tiny,good_set,sizeof tiny);
 tiny[1].size=600*MIB; /* fits FAT32, not the 500 MiB partition */
 assert(bootmedia_check(tiny,4,NULL,&r)==1);
 assert(r.issues&BOOTMEDIA_ISSUE_TOTAL_TOO_LARGE);
 bootmedia_options_t big_part={2ULL*1024*MIB,0};
 assert(bootmedia_check(tiny,4,&big_part,&r)==0); /* bigger partition */

 /* duplicates, unknown extras, wrong case, bad entries */
 bootmedia_entry_t dup[5];
 memcpy(dup,good_set,sizeof good_set);
 dup[4]=(bootmedia_entry_t){BOOTMEDIA_KERNEL_NAME,12*MIB,NULL};
 assert(bootmedia_check(dup,5,NULL,&r)==1);
 assert(r.issues&BOOTMEDIA_ISSUE_DUPLICATE_FILE);
 bootmedia_entry_t extra[5];
 memcpy(extra,good_set,sizeof good_set);
 extra[4]=(bootmedia_entry_t){"kexec-ubuntu.sh",2048,NULL};
 assert(bootmedia_check(extra,5,NULL,&r)==0); /* warning only */
 assert(r.issues&BOOTMEDIA_ISSUE_UNKNOWN_FILE&&r.warning_count==1);
 memcpy(tiny,good_set,sizeof tiny);
 tiny[0].name="BZIMAGE"; /* FAT32 would find it; loader may not */
 assert(bootmedia_check(tiny,4,NULL,&r)==0);
 assert(r.has_kernel&&(r.issues&BOOTMEDIA_ISSUE_NAME_CASE));
 bootmedia_entry_t bad[2]={{NULL,10,NULL},{"boot/",10,NULL}};
 assert(bootmedia_check(bad,2,NULL,&r)==1);
 assert(r.issues&BOOTMEDIA_ISSUE_BAD_ENTRY);

 /* listing without text contents: present but unchecked */
 memcpy(tiny,good_set,sizeof tiny);
 tiny[2].text=NULL; tiny[3].text=NULL;
 assert(bootmedia_check(tiny,4,NULL,&r)==0);
 assert(r.issues&BOOTMEDIA_ISSUE_CONTENT_UNCHECKED&&r.warning_count==1);
 /* contents longer than the listed size: inconsistent entry */
 memcpy(tiny,good_set,sizeof tiny);
 tiny[3].size=2;
 assert(bootmedia_check(tiny,4,NULL,&r)==1);
 assert(r.issues&BOOTMEDIA_ISSUE_BAD_ENTRY);

 /* cmdline parsing: root label, last root= wins, non-LABEL root */
 char label[BOOTMEDIA_ROOT_LABEL_MAX]; int tokens=0;
 assert(bootmedia_parse_cmdline("quiet root=LABEL=a root=LABEL=b\n",
        label,sizeof label,&tokens)==0);
 assert(strcmp(label,"b")==0&&tokens==3);
 assert(bootmedia_parse_cmdline("root=/dev/sda2 quiet",
        label,sizeof label,&tokens)==0);
 assert(label[0]=='\0'&&tokens==2);
 assert(bootmedia_parse_cmdline("quiet splash",label,sizeof label,
        &tokens)==1); /* well-formed, no root= */
 assert(bootmedia_parse_cmdline("",label,sizeof label,&tokens)==-1);
 assert(bootmedia_parse_cmdline("  \n ",label,sizeof label,&tokens)==-1);
 assert(bootmedia_parse_cmdline(NULL,label,sizeof label,&tokens)==-1);
 assert(bootmedia_parse_cmdline("root=LABEL=x\x01y",label,sizeof label,
        &tokens)==-1); /* control character */
 /* cmdline present but no root= is an error in the full check */
 const char *no_root="quiet splash\n";
 memcpy(tiny,good_set,sizeof tiny);
 tiny[2].text=no_root;
 tiny[2].size=(unsigned long long)strlen(no_root);
 assert(bootmedia_check(tiny,4,NULL,&r)==1);
 assert(r.issues&BOOTMEDIA_ISSUE_CMDLINE_NO_ROOT);

 /* vram parsing: hex/decimal/whitespace, garbage, overflow */
 unsigned long long v=0;
 assert(bootmedia_parse_vram("0x20000000\n",&v)==0&&v==512*MIB);
 assert(bootmedia_parse_vram(" 536870912 \r\n",&v)==0&&v==512*MIB);
 assert(bootmedia_parse_vram("0X40000000",&v)==0&&v==1024*MIB);
 assert(bootmedia_parse_vram("",&v)==-1);
 assert(bootmedia_parse_vram("512MB",&v)==-1); /* undocumented suffix */
 assert(bootmedia_parse_vram("0x",&v)==-1);
 assert(bootmedia_parse_vram("-1",&v)==-1);
 assert(bootmedia_parse_vram("0x10000000000000000",&v)==-1); /* overflow */
 assert(bootmedia_parse_vram(NULL,&v)==-1);
 assert(bootmedia_parse_vram("0x20000000",NULL)==-1);
 /* bad / out-of-range vram in the full check */
 const char *bad_vram="lots\n";
 memcpy(tiny,good_set,sizeof tiny);
 tiny[3].text=bad_vram;
 tiny[3].size=(unsigned long long)strlen(bad_vram);
 assert(bootmedia_check(tiny,4,NULL,&r)==1);
 assert((r.issues&BOOTMEDIA_ISSUE_BAD_VRAM)&&r.vram_bytes==0);
 const char *zero_vram="0\n";
 tiny[3].text=zero_vram;
 tiny[3].size=(unsigned long long)strlen(zero_vram);
 assert(bootmedia_check(tiny,4,NULL,&r)==1);
 assert(r.issues&BOOTMEDIA_ISSUE_VRAM_OUT_OF_RANGE);
 const char *odd_vram="0x20000001\n"; /* not MiB-aligned */
 tiny[3].text=odd_vram;
 tiny[3].size=(unsigned long long)strlen(odd_vram);
 assert(bootmedia_check(tiny,4,NULL,&r)==1);
 assert(r.issues&BOOTMEDIA_ISSUE_VRAM_OUT_OF_RANGE);
 const char *huge_vram="0x400000000\n"; /* 16 GiB carveout: implausible */
 tiny[3].text=huge_vram;
 tiny[3].size=(unsigned long long)strlen(huge_vram);
 assert(bootmedia_check(tiny,4,NULL,&r)==1);
 assert(r.issues&BOOTMEDIA_ISSUE_VRAM_OUT_OF_RANGE);

 /* issue names are stable and never NULL */
 assert(strcmp(bootmedia_issue_name(BOOTMEDIA_ISSUE_MISSING_KERNEL),
        "missing-kernel")==0);
 assert(strcmp(bootmedia_issue_name(BOOTMEDIA_ISSUE_BAD_VRAM),
        "bad-vram")==0);
 assert(strcmp(bootmedia_issue_name(0),"unknown")==0);
 assert(strcmp(bootmedia_issue_name(1u<<30),"unknown")==0);

 puts("test_bootmedia: all tests passed");
 return 0;
}
