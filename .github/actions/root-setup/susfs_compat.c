// SPDX-License-Identifier: GPL-2.0-only
/*
 * SUSFS compatibility layer for KazeSU
 * Provides the functions expected by the main SUSFS patch
 */
#include <linux/version.h>
#include <linux/sched.h>
#include <linux/cred.h>
#include <linux/jump_label.h>
#include <linux/static_key.h>
#include <linux/fs.h>
#include <linux/sched/task.h>
#include <linux/susfs.h>
#include <linux/susfs_def.h>

#include "policy/allowlist.h"
#include "feature/sucompat.h"
#include "selinux/selinux.h"
#include "klog.h"

/*
 * susfs_is_current_proc_no_su - Check if current process is marked as no-su
 * This mirrors the susfs_def.h inline function but exported for module use
 */
bool susfs_is_current_proc_no_su(void)
{
    return test_thread_flag(TIF_PROC_NO_SU);
}

/*
 * susfs_is_sdcard_android_data_not_decrypted - Check if sdcard is not decrypted
 * KazeSU doesn't track this state, return false (decrypted)
 */
bool susfs_is_sdcard_android_data_not_decrypted(void)
{
    return false;
}

/*
 * susfs_is_current_ksu_domain - Check if current process is in ksu SELinux domain
 * Maps to KazeSU's is_ksu_domain()
 */
bool susfs_is_current_ksu_domain(void)
{
    return is_ksu_domain();
}

/*
 * ksu_su_compat_enabled - Already defined in sucompat.c, extern here for SUSFS
 */
extern bool ksu_su_compat_enabled;

/*
 * __ksu_is_allow_uid_for_current - Check if uid is allowed for current
 * Already defined in allowlist.c, extern here for SUSFS
 */
extern bool __ksu_is_allow_uid_for_current(uid_t uid);

/*
 * ksu_is_input_hook_enabled - Input hook static key
 * KazeSU uses tracepoint hooking, not input hook, so this is always false
 */
struct static_key_true ksu_is_input_hook_enabled = STATIC_KEY_TRUE_INIT_FALSE;

/*
 * ksu_is_init_rc_hook_enabled - Init rc hook static key
 * KazeSU uses tracepoint hooking, not init rc hook
 */
struct static_key_true ksu_is_init_rc_hook_enabled = STATIC_KEY_TRUE_INIT_FALSE;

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
int ksu_setup_preinit_file(struct filename **filename_ptr, struct user_arg_ptr *argv_user)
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
 * ksu_handle_execveat - Already defined in sucompat.c for tracepoint mode
 * This is just a forward declaration for SUSFS patch
 */
extern int ksu_handle_execveat(int *fd, struct filename **filename_ptr, void *argv,
    void *envp, int *flags);

/*
 * ksu_handle_execveat_sucompat - Already defined in sucompat.c
 */
extern int ksu_handle_execveat_sucompat(const char __user **filename_user, int orig_nr, struct pt_regs *regs);

/*
 * ksu_handle_faccessat - Manual hook for faccessat
 * Not used in tracepoint mode, stub for SUSFS patch
 */
int ksu_handle_faccessat(int *dfd, struct filename **filename, int *mode, int *__unused_flags)
{
    return 0;
}

/*
 * ksu_handle_stat - Manual hook for stat
 * Not used in tracepoint mode, stub for SUSFS patch
 */
int ksu_handle_stat(int *dfd, struct filename **filename, int *flags)
{
    return 0;
}

/*
 * ksu_handle_vfs_fstat - Manual hook for vfs_fstat
 * Not used in tracepoint mode, stub for SUSFS patch
 */
void ksu_handle_vfs_fstat(int fd, loff_t *kstat_size_ptr)
{
}

/*
 * ksu_handle_setresuid - Manual hook for setresuid
 * Not used in tracepoint mode, stub for SUSFS patch
 */
int ksu_handle_setresuid(uid_t ruid, uid_t euid, uid_t suid)
{
    return 0;
}

/*
 * ksu_handle_sys_reboot - Manual hook for sys_reboot
 * Not used in tracepoint mode, stub for SUSFS patch
 */
int ksu_handle_sys_reboot(int magic1, int magic2, unsigned int cmd, void __user **arg)
{
    return 0;
}
