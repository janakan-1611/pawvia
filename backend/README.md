# PAWVIA C++17 Backend

Modular REST API backend for **PAWVIA – Community Pet Directory** using **C++17**, **cpp-httplib**, **nlohmann/json**, **OpenSSL (PBKDF2-SHA256)**, and **SQLite3**.

## Build on Windows (MSYS2 UCRT64)

```powershell
$env:Path = 'C:\msys64\ucrt64\bin;' + $env:Path
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

## Run

```powershell
.\build\pawvia_server.exe 8080 pawvia.db
```

Environment variables (optional):
- `PAWVIA_PORT` (default `8080`)
- `PAWVIA_DB_PATH` (default `pawvia.db`)
