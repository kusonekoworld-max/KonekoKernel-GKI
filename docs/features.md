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
| KazeSU | KernelSU-based root solution from the SukiSU lineage. Ships an officially signed manager APK; kernel builds track its latest release. | [KazeSU/KazeSU](https://github.com/KazeSU/KazeSU) |

---

## Kernel Patch Module (KPM)

Loadable kernel modules for root implementations built on [KernelPatch](https://github.com/bmax121/KernelPatch).

> [!WARNING]
> **KPM is opt-in and inert without KernelPatch.** `KazeSU` and `SukiSU-Ultra` are the only trees that define `config KPM`, but their `kernel/extension/kpm/kpm.c` is a **KernelPatch bridge**, not an implementation: it resolves `__arm64_sys_truncate`, calls it with `SUKISU_KPM_SUPERCALL_MAGIC`, and expects KernelPatch to answer with `SUKISU_KPM_ABI_VERSION`. The file says so itself — *"Both built-in and LKM modes use the same KernelPatch kernel-only bridge"*. On a stock GKI tree the probe fails and every KPM ioctl returns `-EOPNOTSUPP`.

`use_kpm` therefore defaults to off. Turning it on sets `CONFIG_KPM=y` (plus `KALLSYMS`/`KALLSYMS_ALL`), the build emits a warning that KernelPatch is still required, and the summary reports `KPM: enabled (bridge only — needs KernelPatch, which this kernel does not carry)`. Requesting it for a flavor that does not define the symbol is a loud no-op rather than a failure, so `All` matrices keep building.

To get a working KPM you need a kernel built with [KernelPatch](https://github.com/bmax121/KernelPatch) itself — that is a separate project and out of scope here.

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

> [!IMPORTANT]
> **KazeSU** builds skip the in-tree NoMount integration. KazeSU vendors NoMount as an out-of-tree LKM and its `ksud` loads the driver itself, so the in-tree hooks would give the device a second driver for the same protocol. The build summary reports `NoMount: built-in (ksud)`.

> [!IMPORTANT]
> **KazeSU** also takes SUSFS as a loadable module, not as kernel code. Upstream builds `susfs_guard_lkm.ko` per KMI, embeds the image into `ksud`, and loads it at boot (`susfs autoload`) or on demand (`ksud susfs load`); it deliberately skips loading when SUSFS already answers the ABI query, so a built-in port would only shadow it. The kernel is therefore built **without** the in-tree SUSFS patches — forcing them in makes the susfs4ksu patch reference KSU entry points KazeSU does not implement (`ksu_handle_execveat`, `ksu_handle_vfs_fstat`, `ksu_selinux_hide_running`, …) and `vmlinux` stops linking. The build summary reports `SUSFS: loadable module (loaded by ksud)`.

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
| Performance Tuning | Kernel configuration and tuning options | [WildKernels/kernel_patches](https://github.com/WildKernels/kernel_patches/tree/main/common) |

---

## Container Runtime

| Feature | Description | Source |
|---------|-------------|--------|
| DroidSpaces-OSS | LXC-inspired container runtime for Android/Linux | [ravindu644/Droidspaces-OSS](https://github.com/ravindu644/Droidspaces-OSS) |

---

> [!TIP]
> **Installation** — see [Installation Guide](installation.md).
