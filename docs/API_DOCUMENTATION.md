# PAWVIA REST API Documentation

**Base URL (Local):** `http://127.0.0.1:8080/api`  
**Android Emulator:** `http://10.0.2.2:8080/api`  
**Authentication:** Bearer token header (`Authorization: Bearer <token>`)

---

## Health & Statistics

| Method | Endpoint | Auth | Description |
|---|---|---|---|
| `GET` | `/api/health` | Public | Server health check |
| `GET` | `/api/dashboard/stats` | Public | Live aggregated counts (pets, dogs, cats, vaccinated, overdue, lost, adoptions, announcements) |

## Authentication

| Method | Endpoint | Auth | Description |
|---|---|---|---|
| `POST` | `/api/auth/register` | Public | Register a new community account (`username`, `email`, `password`, `community_area`, `share_contact_consent`) |
| `POST` | `/api/auth/login` | Public | Login with email/password; returns persistent Bearer token |
| `POST` | `/api/auth/logout` | Bearer | Revoke current session token |
| `POST` | `/api/auth/forgot-password` | Public | Password reset request (SMTP delivery is a documented placeholder in local mode) |
| `GET` | `/api/auth/me` | Bearer | Return currently authenticated user summary |

## Users & Notifications

| Method | Endpoint | Auth | Description |
|---|---|---|---|
| `GET` | `/api/users/profile` | Bearer | Profile details + `my_pets`, `my_reports`, `my_enquiries`, `unread_notifications` |
| `PUT` | `/api/users/profile` | Bearer | Update username, area, phone, preferences, and contact consent |
| `GET` | `/api/notifications` | Bearer | List user notifications (reminders, alerts, announcements) |
| `PUT` | `/api/notifications/{id}/read` | Bearer | Mark notification as read |

## Pets Directory

| Method | Endpoint | Auth | Description |
|---|---|---|---|
| `GET` | `/api/pets` | Optional | Search & filter pets (`?search=&category=&area=`) |
| `GET` | `/api/pets/{id}` | Optional | Detailed pet profile including vaccinations, medical records, and photos |
| `POST` | `/api/pets` | Bearer | Register a new pet |
| `PUT` | `/api/pets/{id}` | Owner / Mod / Admin | Update pet record |
| `DELETE` | `/api/pets/{id}` | Owner / Admin | Soft-delete own pet record |
| `POST` | `/api/pets/{id}/favourite` | Bearer | Toggle favourite state |

## Vaccinations

| Method | Endpoint | Auth | Description |
|---|---|---|---|
| `GET` | `/api/vaccinations` | Public | List vaccinations (`?pet_id=`) sorted by overdue/due-soon first |
| `POST` | `/api/vaccinations` | Owner / Mod / Admin | Log vaccination record and auto-sync parent pet vaccination status |
| `PUT` | `/api/vaccinations/{id}` | Owner / Mod / Admin | Update vaccination record and recompute parent pet status |

## Lost & Found

| Method | Endpoint | Auth | Description |
|---|---|---|---|
| `GET` | `/api/reports` | Public | Search/filter lost & found reports (`?type=&status=&search=&area=`) |
| `POST` | `/api/reports` | Bearer | Submit lost or found report (lost alerts automatically notify active members) |
| `PUT` | `/api/reports/{id}` | Owner / Mod / Admin | Mark reunited, verify/reject (mod/admin), or flag inappropriate content (any auth user) |
| `DELETE` | `/api/reports/{id}` | Owner / Admin | Delete report |

## Adoptions

| Method | Endpoint | Auth | Description |
|---|---|---|---|
| `GET` | `/api/adoptions` | Optional | List approved adoptions (moderators/admins also see `pending_approval`) |
| `POST` | `/api/adoptions` | Bearer | Create adoption listing (auto-approved for mod/admin; pending otherwise) |
| `PUT` | `/api/adoptions/{id}` | Bearer / Mod / Admin | Submit enquiry (`enquiry_message`) or approve/update status |

## Announcements

| Method | Endpoint | Auth | Description |
|---|---|---|---|
| `GET` | `/api/announcements` | Public | List community notices, events, awareness, and vaccination camps |
| `POST` | `/api/announcements` | Mod / Admin | Publish announcement and broadcast notifications |

## Admin

| Method | Endpoint | Auth | Description |
|---|---|---|---|
| `GET` | `/api/admin/dashboard` | Admin | Admin KPIs and recent audit actions |
| `GET` | `/api/admin/users` | Admin | List registered users and pet counts |
| `GET` | `/api/admin/reports` | Admin | Moderation queue for reports and adoptions |
| `POST` | `/api/admin/backup` | Admin | Trigger online SQLite database backup |
| `POST` | `/api/admin/run-reminders` | Admin | Run vaccination overdue reminder scan immediately |

## Error Response Format

```json
{
  "success": false,
  "error": "Human-readable error message"
}
```
