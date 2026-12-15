# Process adapter

The process adapter is the OS boundary between the runtime core and a configured execution stack.

## Implemented

- `ProcessLaunchSpec` passes an absolute executable path, argument vector, optional working directory and explicit environment entries.
- `PosixProcessAdapter` uses POSIX process primitives on Linux/Android. It does not invoke a shell, concatenate a command string or infer a Wine/FEX command line.
- Launch reports whether `execve` succeeded. A close-on-exec status pipe distinguishes a successful exec from child setup/exec errors.
- `poll` reports running/completed state and exit status; `terminate` sends an explicitly selected signal.
- Environment overrides use `KEY=VALUE`; inherited environment is enabled by default and can be disabled.

## Integration contract

The caller must construct and validate the exact executable and argument vector for its packaged runtime stack. This layer deliberately does not assume whether Wine is started directly, through FEX, or through a distribution-specific wrapper. The actual arrangement depends on the selected Wine build, FEX integration mode, root filesystem and ABI packaging.

## Limits

- This is a low-level process primitive, not a Windows game launcher.
- It does not provision/mount rootfs, configure Wine, initialize FEX, create Vulkan surfaces, load DXVK, or manage Android UI/activity lifecycle.
- The caller owns process lifetime and must poll/reap child processes.
- POSIX process support and successful Android compilation do not establish end-to-end compatibility; device tests are still required.
