#!/usr/bin/env python3
"""Fix security/selinux/status.c context for SUSFS patch on android13-5.15.

The SUSFS patch expects specific context around the #include lines that may
have drifted in newer sublevels. This script ensures the context matches
what the patch expects.

Usage: susfs_selinux_status_context.py <kernel/common>
"""

import os
import re
import sys
from pathlib import Path
from typing import NoReturn


def die(msg: str) -> NoReturn:
    sys.exit(f"ERROR: {msg}")


def main() -> None:
    if len(sys.argv) != 2:
        die("usage: susfs_selinux_status_context.py <kernel/common>")
    
    path = Path(sys.argv[1]) / "security/selinux/status.c"
    if not path.exists():
        print(f"  {path}: not found (nothing to do)")
        return
    
    src = path.read_text(encoding="utf-8", errors="replace")
    original = src
    
    # The patch expects this exact context at the top:
    # #include "avc.h"
    # #include "security.h"
    # 
    # /*
    #  * The selinux_status_page shall be exposed...
    
    # Find the two includes and ensure blank line after security.h before /*
    # Handle various whitespace variations
    
    # Pattern: #include "avc.h" ... #include "security.h" ... /*
    # Replace with: #include "avc.h"\n#include "security.h"\n\n/*
    pattern = r'(#include "avc\.h"\s*\n\s*#include "security\.h"\s*\n)\s*(?=/\*)'
    replacement = r'\1\n'
    
    new_src = re.sub(pattern, replacement, src, count=1)
    
    # Also try alternative: maybe avc.h is not there, just security.h
    if new_src == src:
        pattern2 = r'(#include "security\.h"\s*\n)\s*(?=/\*)'
        replacement2 = r'\1\n'
        new_src = re.sub(pattern2, replacement2, src, count=1)
    
    if new_src != src:
        path.write_text(new_src, encoding="utf-8")
        print(f"  {path}: fixed blank line after security.h")
    else:
        print(f"  {path}: context already matches")
    
    # Check the function context for selinux_status_update_setenforce
    # The patch expects:
    #     if (state->status_page) {
    #         status = page_address(state->status_page);
    # And adds SUSFS check after status = page_address...
    
    if "void selinux_status_update_setenforce(struct selinux_state *state," not in src:
        print(f"  WARNING: selinux_status_update_setenforce signature may have changed")
    
    if "void selinux_status_update_policyload(struct selinux_state *state," not in src:
        print(f"  WARNING: selinux_status_update_policyload signature may have changed")


if __name__ == "__main__":
    main()