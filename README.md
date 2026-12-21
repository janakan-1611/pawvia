# PAWVIA – Community Pet Directory

**Student:** LOKESHSAN M L | **Register No.:** 2526J0856 | **Department:** II B.Sc.IT – A  
**Stack:** Flutter (Dart, Material 3) · C++17 (`cpp-httplib`, `nlohmann/json`, OpenSSL PBKDF2-SHA256) · SQLite3

---

## Project Structure

```text
PAWVIA/
├── frontend/          # Flutter Material 3 mobile application
├── backend/           # Modular C++17 REST API + cpp-httplib + SQLite3 + tests
├── database/          # schema.sql & seed.sql
├── docs/              # API_DOCUMENTATION.md, DATABASE_DESIGN.md, PROJECT_REPORT.md
├── scripts/           # setup.sh & run.sh
└── README.md
```

## Demo Accounts (Seeded Automatically on First Backend Startup)

| Role | Email | Password |
|---|---|---|
| **Admin** | `admin@pawvia.local` | `Admin@1234` |
| **Moderator** | `moderator@pawvia.local` | `Mod@1234` |
| **Member** | `lokeshsan@pawvia.local` | `Pawvia@123` |
| **Member** | `ananya@pawvia.local` | `Pawvia@123` |

## 1. Build & Run C++17 Backend (Windows MSYS2 UCRT64)

```powershell
$env:Path = 'C:\msys64\ucrt64\bin;' + $env:Path
cd backend
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
.\build\pawvia_server.exe 8080 pawvia.db
```

The server listens on `http://0.0.0.0:8080` and automatically initializes `pawvia.db` from `database/schema.sql` and `database/seed.sql`.

## 2. Run Flutter Frontend & Build Android APK

> Requires **Flutter SDK** (`>= 3.2.0`) and **Android SDK / JDK 17** for APK builds.

```powershell
cd frontend
flutter pub get
flutter analyze
flutter test

# Run on Android Emulator (uses http://10.0.2.2:8080/api automatically)
flutter run

# Run against a physical phone on the same Wi-Fi network
flutter run --dart-define=API_BASE_URL=http://<YOUR_PC_LAN_IP>:8080/api

# Build release Android APK
flutter build apk --release --dart-define=API_BASE_URL=http://<SERVER_IP>:8080/api
```

Note: If `frontend/android/` platform files are not yet generated in this repo, run `flutter create .` inside `frontend/` once Flutter is installed (it will keep `lib/`, `test/`, and `pubspec.yaml` intact).

## 3. Documentation
- [API Documentation](docs/API_DOCUMENTATION.md)
- [Database Design](docs/DATABASE_DESIGN.md)
- [College Project Report](docs/PROJECT_REPORT.md)

## 4. Documented Configuration Placeholders
- **Password Reset Email (`POST /api/auth/forgot-password`):** Requires an SMTP provider (e.g., SendGrid/Mailgun) for real email delivery.
- **Image Uploads:** Accepts photo URLs (`primary_photo_url` / `photo_url`); multipart upload or object storage can be added later.
- **Production HTTPS:** Deploy behind a TLS reverse proxy (Nginx/Caddy) instead of plain HTTP.
