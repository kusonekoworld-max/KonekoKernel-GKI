// SPDX-License-Identifier: GPL-2.0-only
/*
 * SUSFS compatibility layer for KazeSU
 * Provides the functions and variables expected by the main SUSFS patch.
 * The SUSFS patch was written for tiann/KernelSU which uses static_key_true
 * for feature flags. KazeSU uses plain bools, so we bridge the difference.
 */
#include <linux/version.h>
#include <linux/sched.h>
#include <linux/cred.h>
#include <linux/jump_label.h>
#include <linux/static_key.h>
#include <linux/fs.h>
#include <linux/security.h>
#include <linux/string.h>
#include <linux/sched/task.h>
#include <linux/uaccess.h>
#include <linux/susfs.h>
#include <linux/susfs_def.h>

#include "policy/allowlist.h"
#include "feature/sucompat.h"
#include "selinux/selinux.h"
#include "supercall/supercall.h"
#include "uapi/supercall.h"
#include "klog.h"

/*
 * ============================================================
 * Static key bridges: SUSFS expects static_key_true, KazeSU uses bool
 * ============================================================
 */

/* ksu_su_compat_enabled - KazeSU always has su_compat enabled (true) */
struct static_key_true ksu_su_compat_enabled = 
    { .key = { .enabled = ATOMIC_INIT(1) } };

/* ksu_is_input_hook_enabled - KazeSU uses tracepoint hooking, not input hook */
struct static_key_true ksu_is_input_hook_enabled = 
    { .key = { .enabled = ATOMIC_INIT(0) } };

/* ksu_is_init_rc_hook_enabled - KazeSU uses tracepoint hooking, not init rc hook */
struct static_key_true ksu_is_init_rc_hook_enabled = 
    { .key = { .enabled = ATOMIC_INIT(0) } };

/*
 * ============================================================
 * Function stubs expected by SUSFS patch
 * ============================================================
 */

/*
 * susfs_is_current_ksu_domain - Check if current process is in ksu SELinux domain
 * Maps to KazeSU's is_ksu_domain()
 */
bool susfs_is_current_ksu_domain(void)
{
    return is_ksu_domain();
}

/*
 * __ksu_is_allow_uid_for_current - Check if uid is allowed for current
 * Already defined in allowlist.c, extern here for SUSFS priority UID filter
 */
extern bool __ksu_is_allow_uid_for_current(uid_t uid);

/*
 * ksu_handle_input_handle_event - Input hook handler for SUSFS
 * Not implemented in KazeSU tracepoint mode, stub for SUSFS patch
 */
int __weak ksu_handle_input_handle_event(unsigned int *type, unsigned int *code, int *value)
{
    return 0;
}

/*
 * ksu_handle_post_execveat_sucompat - Post-execveat handling for su_compat
 * Not implemented in KazeSU tracepoint mode
 */
int ksu_handle_post_execveat_sucompat(int *fd, struct filename **filename_ptr, void *argv,
    void *envp, int *flags, int *retval)
{
    return 0;
}

/*
 * ksu_setup_preinit_file - Setup preinit file
 * Not implemented in KazeSU
 */
int ksu_setup_preinit_file(struct filename **filename_ptr, void *argv_user)
{
    return 0;
}

/*
 * ksu_preinit_handle_post_execveat - Handle preinit post-execveat
 * Not implemented in KazeSU
 */
int ksu_preinit_handle_post_execveat(int *fd, struct filename **filename_ptr,
    void *argv_user, void *envp_user, int *flags, int *retval, int *preinit_fd)
{
    return 0;
}

/*
 * ksu_handle_execveat - Manual-hook entry point for the SUSFS patch.
 * KazeSU only provides this in manual-hook builds; in tracepoint builds the
 * SUSFS call site still needs the symbol, so keep a weak no-op fallback.
 */
int __weak ksu_handle_execveat(int *fd, struct filename **filename_ptr, void *argv,
    void *envp, int *flags)
{
    return 0;
}

/*
 * ksu_handle_execveat_sucompat - SUSFS patch ABI (five arguments).
 * KazeSU's tracepoint entry point has a different prototype
 * (filename, syscall nr, pt_regs) and is renamed to
 * kaze_handle_execveat_sucompat by the integration step.
 */
int __weak ksu_handle_execveat_sucompat(int *fd, struct filename **filename_ptr, void *argv,
    void *envp, int *flags)
{
    return 0;
}

/*
 * ksu_handle_faccessat - Manual hook for faccessat
 * Not used in tracepoint mode, stub for SUSFS patch
 */
int __weak ksu_handle_faccessat(int *dfd, struct filename **filename, int *mode, int *__unused_flags)
{
    return 0;
}

/*
 * ksu_handle_stat - Manual hook for stat
 * Not used in tracepoint mode, stub for SUSFS patch
 */
int __weak ksu_handle_stat(int *dfd, struct filename **filename, int *flags)
{
    return 0;
}

/*
 * ksu_handle_vfs_fstat - Manual hook for vfs_fstat
 * Not used in tracepoint mode, stub for SUSFS patch
 */
void __weak ksu_handle_vfs_fstat(int fd, loff_t *kstat_size_ptr)
{
}

/*
 * ksu_handle_sys_read - Manual hook for sys_read
 * Only used in manual hook mode (CONFIG_KSU_MANUAL_HOOK), stub for SUSFS patch
 */
void __weak ksu_handle_sys_read(unsigned int fd)
{
}

/*
 * ksu_handle_setresuid - Manual hook for setresuid
 * Not used in tracepoint mode, stub for SUSFS patch.
 * Marked __weak to avoid duplicate symbol if kernel common tree provides one.
 */
int __weak ksu_handle_setresuid(uid_t ruid, uid_t euid, uid_t suid)
{
    return 0;
}

/*
 * ksu_handle_sys_reboot - SUSFS supercall dispatcher.
 *
 * The main SUSFS patch hooks SYSCALL_DEFINE4(reboot) and calls this entry
 * point for every reboot syscall. KazeSU's own install-fd handler is renamed
 * to kaze_handle_sys_reboot by the integration step, so this function owns the
 * SUSFS_MAGIC command space while the original handler keeps the KernelSU
 * magic.
 *
 * Without this dispatcher the SUSFS SHOW_VERSION command never reaches
 * fs/susfs.c: the manager's `ksud susfs status` sees ERR_CMD_NOT_SUPPORTED and
 * reports SUSFS as unsupported even though the kernel was patched.
 *
 * In tracepoint builds the KSU install-fd magic is already handled by the
 * reboot kprobe, so returning -EINVAL lets kernel/reboot.c continue the normal
 * flow without installing a second fd. Manual-hook builds still need to call
 * KazeSU's handler directly because they have no kprobe.
 */
int ksu_handle_sys_reboot(int magic1, int magic2, unsigned int cmd, void __user **arg)
{
    if (magic1 == KSU_INSTALL_MAGIC1 && magic2 == SUSFS_MAGIC &&
        current_uid().val == 0) {
        switch (cmd) {
#ifdef CONFIG_KSU_SUSFS_SUS_PATH
        case CMD_SUSFS_ADD_SUS_PATH:
            susfs_add_sus_path(arg);
            return 0;
        case CMD_SUSFS_ADD_SUS_PATH_LOOP:
            susfs_add_sus_path_loop(arg);
            return 0;
        case CMD_SUSFS_SET_SUS_PATH_UID_FILTER:
            susfs_set_sus_path_uid_filter(arg);
            return 0;
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_MOUNT
        case CMD_SUSFS_HIDE_SUS_MNTS_FOR_NON_SU_PROCS:
            susfs_set_hide_sus_mnts_for_non_su_procs(arg);
            return 0;
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_KSTAT
        case CMD_SUSFS_ADD_SUS_KSTAT:
        case CMD_SUSFS_ADD_SUS_KSTAT_STATICALLY:
            susfs_add_sus_kstat(arg);
            return 0;
        case CMD_SUSFS_UPDATE_SUS_KSTAT:
            susfs_update_sus_kstat(arg);
            return 0;
#endif
#ifdef CONFIG_KSU_SUSFS_SPOOF_UNAME
        case CMD_SUSFS_SET_UNAME:
            susfs_set_uname(arg);
            return 0;
#endif
#ifdef CONFIG_KSU_SUSFS_ENABLE_LOG
        case CMD_SUSFS_ENABLE_LOG:
            susfs_enable_log(arg);
            return 0;
#endif
#ifdef CONFIG_KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG
        case CMD_SUSFS_SET_CMDLINE_OR_BOOTCONFIG:
            susfs_set_cmdline_or_bootconfig(arg);
            return 0;
#endif
#ifdef CONFIG_KSU_SUSFS_OPEN_REDIRECT
        case CMD_SUSFS_ADD_OPEN_REDIRECT:
            susfs_add_open_redirect(arg);
            return 0;
#endif
#ifdef CONFIG_KSU_SUSFS_SUS_MAP
        case CMD_SUSFS_ADD_SUS_MAP:
            susfs_add_sus_map(arg);
            return 0;
#endif
#ifdef CONFIG_KSU_SUSFS_PRIORITY_UID_FILTER
        case CMD_SUSFS_SET_PRIORITY_UID_FILTER:
            susfs_set_priority_uid_filter(arg);
            return 0;
#endif
        case CMD_SUSFS_ENABLE_AVC_LOG_SPOOFING:
            susfs_set_avc_log_spoofing(arg);
            return 0;
        case CMD_SUSFS_SHOW_ENABLED_FEATURES:
            susfs_get_enabled_features(arg);
            return 0;
        case CMD_SUSFS_SHOW_VARIANT:
            susfs_show_variant(arg);
            return 0;
        case CMD_SUSFS_SHOW_VERSION:
            susfs_show_version(arg);
            return 0;
        default:
            return -EINVAL;
        }
    }

#ifdef CONFIG_KSU_MANUAL_HOOK
    return kaze_handle_sys_reboot(magic1, magic2, cmd, arg);
#else
    return -EINVAL;
#endif
}

/*
 * SIDs used by the SUSFS AVC log spoofer. KazeSU's SELinux layer resolves
 * the same contexts during cache_sid(); these globals are updated from there
 * via susfs_set_batch_sid().
 */
u32 susfs_ksu_sid __read_mostly = 0;
u32 susfs_priv_app_sid __read_mostly = 0;

void susfs_set_batch_sid(void)
{
    int err;
    const char *priv_app = "u:r:priv_app:s0:c512,c768";

    err = security_secctx_to_secid(KERNEL_SU_CONTEXT,
                                   strlen(KERNEL_SU_CONTEXT),
                                   &susfs_ksu_sid);
    if (err)
        susfs_ksu_sid = 0;

    err = security_secctx_to_secid(priv_app, strlen(priv_app),
                                   &susfs_priv_app_sid);
    if (err)
        susfs_priv_app_sid = 0;

    pr_info("SUSFS: ksu_sid=%u priv_app_sid=%u\n",
            susfs_ksu_sid, susfs_priv_app_sid);
}

/*
 * susfs_init - Initialize SUSFS for KazeSU
 * Called from kernelsu_init() in init.c
 * Sets up static keys and hooks required by SUSFS.
 *
 * fs/susfs.c provides the real (strong) susfs_init() now that the main SUSFS
 * patch is applied. Keep this weak fallback so a tree that includes the compat
 * layer without fs/susfs.c still links.
 */
void __init __weak susfs_init(void)
{
    pr_info("SUSFS: Initializing SUSFS for KazeSU\n");
    
    /* SUSFS static keys are already initialized at compile time via ATOMIC_INIT
     * No runtime initialization needed for the static_key_true variables
     * 
     * The following keys are used by SUSFS patch:
     * - ksu_su_compat_enabled (always true for KazeSU)
     * - susfs_is_sdcard_android_data_not_decrypted (false)
     * - ksu_is_input_hook_enabled (false, tracepoint mode)
     * - ksu_is_init_rc_hook_enabled (false, tracepoint mode)
     */
}
