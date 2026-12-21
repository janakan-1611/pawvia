# PAWVIA – Community Pet Directory
## College Final-Year Project Report

**Student Name:** LOKESHSAN M L  
**Register Number:** 2526J0856  
**Department:** II B.Sc.IT – A  
**Domain:** Local Community  
**Architecture:** Flutter (Material Design 3) + C++17 REST API (`cpp-httplib`) + SQLite3  

---

## 1. Abstract
PAWVIA is a centralized community pet directory mobile application designed to help local neighbourhoods register pets, track vaccination schedules, coordinate lost-and-found reunions, manage adoption listings with moderator approval, and broadcast community announcements. Built with a modern Flutter Material 3 frontend and a high-performance C++17 backend backed by SQLite, PAWVIA prioritizes responsiveness, data persistence, privacy-by-consent, and role-based security.

## 2. Objectives
- Provide a unified directory for local pets with search and category/area filtering.
- Maintain vaccination histories with automatic overdue/due-soon detection and reminders.
- Streamline lost & found pet reporting with moderator verification and reunion status updates.
- Enable verified community adoptions and enquiry tracking.
- Enforce secure password hashing (salted PBKDF2-SHA256), persistent token sessions, RBAC, and consent-based contact sharing.

## 3. System Architecture
```
[ Flutter Mobile App (Dart / Material 3) ]
               |  HTTP / JSON (Bearer Auth)
               v
[ C++17 Backend (cpp-httplib + OpenSSL + nlohmann/json) ]
   |-- Auth / User / Pet / Vaccination Controllers
   |-- Lost & Found / Adoption / Announcement / Admin Controllers
   |-- ReminderService (background thread for overdue vaccines)
               |  Prepared SQL Statements
               v
[ SQLite3 Persistent Database (WAL Mode, 12+1 tables) ]
```

## 4. Security Measures
- **No Plain-Text Passwords:** OpenSSL `PKCS5_PBKDF2_HMAC` (SHA-256, 100,000 iterations, random 16-byte salt, constant-time comparison).
- **Authentication & Sessions:** Cryptographically random 32-byte tokens stored in `auth_sessions` with expiry and revocation on logout.
- **Role-Based Access Control (RBAC):** Admin endpoints require `role = 'admin'`; moderation/announcements require `moderator` or `admin`; users can edit/delete only their own records.
- **Privacy by Consent:** Contact info is hidden unless `contact_consent = true` is explicitly set.
- **Online Backups:** Admins can create live SQLite backups via `POST /api/admin/backup`.

## 5. Testing Summary
- **C++17 Backend (`pawvia_tests`):** Automated unit & live HTTP integration tests covering PBKDF2 hashing, input validation, SQLite schema/seeding, `ReminderService`, registration, duplicate detection (`409`), auth enforcement (`401`), Pet CRUD, vaccination logging, RBAC (`403`/`200`), logout revocation, and malformed JSON handling (`400`).
- **Flutter Frontend (`frontend/test/`):** Unit tests for `ApiService` Bearer headers & error handling, model parsing, and widget tests for `LoginScreen` and `StatusBadge`.

## 6. External Placeholders & Future Enhancements
- **HTTPS / TLS Deployment:** Place the C++ server behind a reverse proxy (e.g., Nginx/Caddy) with TLS certificates in production.
- **SMTP Email Reset:** `/api/auth/forgot-password` provides a documented placeholder endpoint ready for SMTP/SendGrid integration.
- **Cloud Image Storage:** Photo URLs are supported now; Firebase Storage / S3 / local multipart upload can be plugged in for camera uploads.
- **Push Notifications:** In-app notifications work end-to-end; FCM push delivery can be added when connected to a Firebase project.
