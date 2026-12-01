# Kernel Features - Documentation Index

Per-feature documentation for the GKI2 kernels built from this repository.

---

## Root Implementations

Kernel-based su and root access management for Android.

| Root Flavor | Description | Source |
|-------------|-------------|--------|
| KernelSU | Original implementation by [tiann](https://github.com/tiann) — the foundation from which all other variants are derived. | [tiann/KernelSU](https://github.com/tiann/KernelSU) |
| KernelSU-Next | Created by [rifsxd](https://github.com/rifsxd). SUSFS-integrated builds sourced from pershoot. | [KernelSU-Next/KernelSU-Next](https://github.com/KernelSU-Next/KernelSU-Next) · [pershoot/KernelSU-Next](https://github.com/pershoot/KernelSU-Next) |
| ReSukiSU | Fork of SukiSU, also has its own SUSFS-integrated branch. | [ReSukiSU/ReSukiSU](https://github.com/ReSukiSU/ReSukiSU) |
| KazeSU | KernelSU-based root solution from the SukiSU lineage. Ships an officially signed manager APK; kernel builds track its latest release. KPM (`CONFIG_KPM=y`) is enabled on arm64 builds. | [KazeSU/KazeSU](https://github.com/KazeSU/KazeSU) |
| KPM | Kernel Patch Module support bundled with KazeSU, built on KernelPatch. Loadable kernel modules managed from the KazeSU manager. | [KazeSU/KazeSU](https://github.com/KazeSU/KazeSU) · [bmax121/KernelPatch](https://github.com/bmax121/KernelPatch) |

---

## Root Hiding

| Feature | Description | Source |
|---------|-------------|--------|
| susfs4ksu | Root-hiding add-on for KernelSU using kernel patches and a userspace module. Recommended module: [sidex15/susfs4ksu-module](https://github.com/sidex15/susfs4ksu-module). | [simonpunk/susfs4ksu](https://gitlab.com/simonpunk/susfs4ksu) |
| Ptrace Leak Fix | Fixes ptrace info leak on kernels older than 5.16. Internal to root hiding. | [patch](https://github.com/WildKernels/kernel_patches/blob/main/gki_ptrace.patch) |
| Unicode Fix | Prevents path traversal via non-printable Unicode (experimental). Internal to root hiding. | [patch 6.1-](https://github.com/WildKernels/kernel_patches/blob/main/common/unicode_bypass_fix_6.1-.patch) · [patch 6.1+](https://github.com/WildKernels/kernel_patches/blob/main/common/unicode_bypass_fix_6.1+.patch) |

---

## Meta Module

| Module | Description | Source |
|--------|-------------|--------|
| NoMount | Metamodule providing mount-related functionality alongside root implementations. | [maxsteeel/nomount](https://github.com/maxsteeel/nomount) |
| Mountify | Globally mounted modules via OverlayFS. | [backslashxx/mountify](https://github.com/backslashxx/mountify) |

> [!NOTE]
> Only one is required if mounting modules.

<details>
<summary>Which one should I use?</summary>

- **NoMount** — recommended, bundled as `nomount-metamodule` in CI.
- **Mountify** — alternative OverlayFS approach, not bundled — install latest compatible module manually.

</details>

---

## Security

| Feature | Description | Source |
|---------|-------------|--------|
| Baseband Guard | Lightweight LSM blocking unauthorized writes to critical partitions and device nodes. | [vc-teahouse/Baseband-guard](https://github.com/vc-teahouse/Baseband-guard) |

---

## Networking

| Feature | Description | Source |
|---------|-------------|--------|
| TCP Congestion Control | BBRv1, BBRv3, CUBIC, BIC, Westwood, HTCP | `CONFIG_TCP_CONG_BBR` / `CONFIG_TCP_CONG_CUBIC` etc |
| WireGuard | Built-in VPN support | `CONFIG_WIREGUARD` |
| IP Set / IPv6 NAT | Advanced firewall capabilities | `CONFIG_IP_SET` / `CONFIG_IP6_NF_NAT` |
| Conntrack / connmark | Connection marking for packet classification | `CONFIG_NF_CONNTRACK` / `CONFIG_NET_ACT_CONNMARK` |
| CIFS | SMB/CIFS network filesystem | `CONFIG_CIFS` |
| TTL Target | Network packet manipulation | `CONFIG_IP_NF_TARGET_TTL` / `CONFIG_IP6_NF_TARGET_HL` |

---

## Debugging, Tracing & BPF

| Feature | Description | Source |
|---------|-------------|--------|
| BTF / eBPF / FUSE-BPF | BPF Type Format, extended BPF, FUSE-BPF interaction | `CONFIG_DEBUG_INFO_BTF` / `CONFIG_BPF_SYSCALL` / `CONFIG_FUSE_BPF` |

---

## Performance

| Feature | Description | Source |
|---------|-------------|--------|
| NTSync | High-performance synchronization primitives compatible with Windows NT kernel API. | [WildKernels/kernel_patches](https://github.com/WildKernels/kernel_patches/tree/main/common/ntsync) |
| Performance Tuning | Kernel configuration and tuning options (memcmp, page/struct layout, prefetch, wakeup, s2idle, skb, log spam, f2fs GC sleep interval). No ext4 or f2fs journal/fsync tuning is applied — see the durability note below. | [WildKernels/kernel_patches](https://github.com/WildKernels/kernel_patches/tree/main/common) |
| I/O Schedulers (BFQ + Kyber) | BFQ for UFS/eMMC responsiveness, Kyber for low-latency storage. Both compiled; the default is selected at runtime (5.15 has no default-scheduler Kconfig). | `CONFIG_IOSCHED_BFQ` / `CONFIG_BFQ_GROUP_IOSCHED` / `CONFIG_MQ_IOSCHED_KYBER` |
| zram + zstd | zram with the zstd compressor. zswap is intentionally not used: on Android it would compress on top of zram. **Writeback is not enabled.** Evicting incompressible pages to a backing device on `/data` produces unbounded background random writes on eMMC/UFS; zram drops what it cannot compress instead. The build fails if `CONFIG_ZRAM_WRITEBACK` reappears. | `CONFIG_ZRAM` / `CONFIG_ZRAM_DEF_COMP_ZSTD` / `CONFIG_CRYPTO_ZSTD` / `CONFIG_ZSTD_COMPRESS` |
| uclamp + Energy Model + Sched MC | Utilization clamping for per-task hints, energy-aware scheduling, topology awareness. | `CONFIG_UCLAMP_TASK` / `CONFIG_ENERGY_MODEL` / `CONFIG_SCHED_MC` / `CONFIG_CPU_FREQ_GOV_SCHEDUTIL` |
| f2fs/ext4 Metadata Perf | f2fs inline xattr/dentry and ext4 metadata options. `fast_commit` is a mount option, not a Kconfig symbol. | `CONFIG_F2FS_FS_XATTR` / `CONFIG_F2FS_FS_POSIX_ACL` / `CONFIG_EXT4_FS_POSIX_ACL` / `CONFIG_EXT4_FS_SECURITY` |
| EROFS | Read-only filesystem for system/vendor partitions with fixed-output compression. 5.15 uses `CONFIG_EROFS_FS_ZIP`; the `CONFIG_EROFS_FS_COMPRESSION*` symbols only exist in newer kernels. | `CONFIG_EROFS_FS` / `CONFIG_EROFS_FS_ZIP` / `CONFIG_EROFS_FS_XATTR` / `CONFIG_EROFS_FS_POSIX_ACL` / `CONFIG_EROFS_FS_SECURITY` |

### Durability is not tuned

The patch set this fork applies deliberately excludes four upstream "performance"
patches that trade crash safety for benchmark numbers:

| Patch | Change | Why it is excluded |
|---|---|---|
| `increase_ext4_default_commit_age` | `JBD2_DEFAULT_MAX_COMMIT_AGE` 5 s → 30 s | widens the window where committed metadata exists only in RAM |
| `f2fs_enlarge_min_fsync_blocks` | `DEF_MIN_FSYNC_BLOCKS` 8 → 20 | more dirty data to lose on a panic or battery pull |
| `f2fs_reduce_congestion` | `DEFAULT_IO_TIMEOUT` 20 ms → 6 ms | pushes writeback harder under load |
| `reduce_cache_pressure` | `vfs_cache_pressure` 100 → 50 | turns graceful eviction into OOM reclaim on 6–8 GB devices |

`CONFIG_ZRAM_WRITEBACK` is likewise not enabled, and a build step fails if it
reappears. zram compression is unaffected — it is a RAM block device, so it
cannot damage a filesystem; only writeback touches `/data`.

---

## Container Runtime

| Feature | Description | Source |
|---------|-------------|--------|
| DroidSpaces-OSS | LXC-inspired container runtime for Android/Linux | [ravindu644/Droidspaces-OSS](https://github.com/ravindu644/Droidspaces-OSS) |

---

> [!TIP]
> **Installation** — see [Installation Guide](installation.md).
