# Ghidra headless Java on macOS

## Required Java (Ghidra 12.2)

From `Ghidra/application.properties` under `GHIDRA_INSTALL_DIR`:

- `application.java.min=25`
- `application.java.compiler=25`
- `application.java.max=` (no upper cap in properties)

## macOS without `/usr/libexec/java_home`

`java` and `/usr/libexec/java_home` report "Unable to locate a Java Runtime" when no Apple/runtime stub is registered. Homebrew OpenJDK still works if `JAVA_HOME` points at the JDK `Home` directory.

## Working JDK

```
JAVA_HOME=/opt/homebrew/opt/openjdk@25/libexec/openjdk.jdk/Contents/Home
```

OpenJDK 25.0.5.1 (Homebrew `openjdk@25`). `/opt/homebrew/opt/openjdk@27` (27.0.1.1) also satisfies min 25.

## Ghidra install

```
GHIDRA_INSTALL_DIR=/opt/homebrew/Cellar/ghidra/12.2/libexec
```

## Command that succeeded (2026-11-27)

From repo root, with exports above and `PATH` including `$JAVA_HOME/bin`:

```bash
export GHIDRA_INSTALL_DIR=/opt/homebrew/Cellar/ghidra/12.2/libexec
export JAVA_HOME=/opt/homebrew/opt/openjdk@25/libexec/openjdk.jdk/Contents/Home
export PATH="$JAVA_HOME/bin:$PATH"
python3 tools/ghidra/import.py --decompile 0x8007cc18
```

Output: `build/ghidra/8007cc18.c` (default path when `OUT` is omitted).

## Future shells

Yes: export `JAVA_HOME` (and put `$JAVA_HOME/bin` on `PATH`) before `analyzeHeadless` or `tools/ghidra/import.py` unless macOS is taught a system JDK (for example `sudo ln -sfn` the Homebrew JDK into `/Library/Java/JavaVirtualMachines/` per Homebrew caveats). `GHIDRA_INSTALL_DIR` is required when Ghidra is not on `PATH` via other means.

`tools/ghidra/import.py` does not set `JAVA_HOME`; the environment must provide it on this machine.