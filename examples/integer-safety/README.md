Run after rebuilding the native interpreter from this branch:

```bat
bin\build_hust_interpreter.bat
bin\HustInterpreter.exe examples\integer-safety\main.hs
```

Expected: three PASS lines, no FAIL or native arithmetic exception. The current bootstrap uses wrapping integer arithmetic; this change does not define checked arithmetic for the future compiler. Division by zero retains the pre-existing bootstrap behavior. The checked-in executable is not rebuilt by this source-only patch.
