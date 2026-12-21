PAWVIA - Community Pet Directory
==================================

Backend (C++ REST API on http://localhost:8080):
  cd backend
  cmake -S . -B build
  cmake --build build --config Release
  Windows: .\build\Release\pawvia.exe (or .\build\pawvia.exe with MinGW/Ninja)
  Linux/macOS: ./build/pawvia

Frontend (Flutter Web):
  cd frontend
  flutter create .
  flutter pub get
  flutter run -d chrome

Phone testing:
  Android emulator: http://10.0.2.2:8080/api/pets
  Physical phone: use your computer's LAN IP address and allow port 8080.
