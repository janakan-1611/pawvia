# PAWVIA Database Design (SQLite)

Schema file: [`database/schema.sql`](../database/schema.sql)  
Seed file: [`database/seed.sql`](../database/seed.sql)

## Pragmas & Reliability
- `PRAGMA foreign_keys = ON;` enforces relational integrity across tables.
- `PRAGMA journal_mode = WAL;` enables concurrent reads with safe writes.
- Prepared statements (`sqlite3_prepare_v2`) are used across all C++ controllers to prevent SQL injection.
- Automatic `AFTER UPDATE` triggers maintain `updated_at` timestamps on core tables.

## Entity Tables

1. **`users`** — Accounts, PBKDF2-SHA256 hashes, roles (`user`, `moderator`, `admin`), privacy consent, and preferences.
2. **`pets`** — Core community pet records linked to `users(id)` with soft-delete (`is_deleted`) and vaccination summary status.
3. **`pet_photos`** — Gallery photos linked to `pets(id)` (`ON DELETE CASCADE`).
4. **`vaccinations`** — Vaccine logs with `next_due_date` and auto-calculated status (`Completed`, `Scheduled`, `Due Soon`, `Overdue`).
5. **`medical_records`** — Vet diagnoses, treatments, and visit dates.
6. **`lost_found_reports`** — Lost/found community reports with moderator verification, reunited tracking, consent flags, and content flagging.
7. **`adoptions`** — Adoption listings with moderator approval workflow.
8. **`adoption_enquiries`** — Enquiries submitted by members (unique per `(adoption_id, applicant_id)`).
9. **`announcements`** — Notices, pet-care awareness, vaccination camps, events, and admin notices.
10. **`notifications`** — Per-user notification inbox populated by overdue reminder jobs, lost alerts, announcements, and adoption enquiries.
11. **`favourites`** — Unique `(user_id, pet_id)` bookmarked pets.
12. **`admin_actions`** — Audit trail for moderation decisions.
13. **`auth_sessions`** *(supporting table)* — Persistent Bearer tokens with expiry timestamps so logout immediately revokes tokens even across server restarts.
