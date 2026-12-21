# PAWVIA Deployment Guide (GitHub Pages + C++17 Backend)

GitHub Pages hosts **static files only** — it cannot compile or run C++ executables (`pawvia_server`).
PAWVIA uses a split production architecture:
- **Frontend (Flutter Web):** `https://lokeshsanmoorthy-rgb.github.io/pawvia/` (deployed via GitHub Actions)
- **Backend (C++17 + SQLite3):** Hosted via Docker on Render / Railway / Fly.io / Koyeb (assigned `PORT`)

---

## Step 1: Deploy the C++17 Backend (Render via Docker)

1. Push this `PAWVIA/` folder as its own repository to `https://github.com/lokeshsanmoorthy-rgb/pawvia` on branch `main`.
2. In [Render](https://render.com/) (or Railway / Fly.io):
   - Click **New → Blueprint** (uses `render.yaml`) **or New → Web Service → Docker**.
   - Select repository `lokeshsanmoorthy-rgb/pawvia`.
   - Dockerfile path: `backend/Dockerfile`, Docker context: `.` (repository root).
   - Set environment variables:
     - `PAWVIA_ALLOWED_ORIGIN`: `https://lokeshsanmoorthy-rgb.github.io`
     - `PAWVIA_DB_PATH`: `/data/pawvia.db`
     - `PAWVIA_BACKUP_DIR`: `/data/backups`
     - `PAWVIA_LOG_FILE`: `/data/pawvia_api.log`
   - *(Optional for permanent storage across redeploys)* Attach a persistent disk mounted at `/data`. On free tier, SQLite works inside the container and re-seeds demo records automatically on restart.
3. Verify your deployed backend URL works:
   ```text
   https://<your-backend-host>/api/health
   ```
   Expected JSON: `{"service":"PAWVIA Community Pet Directory API","success":true,...}`

## Step 2: Connect Frontend to Backend & Deploy GitHub Pages

1. On GitHub, open **`lokeshsanmoorthy-rgb/pawvia` → Settings → Secrets and variables → Actions → Variables**:
   - Create a **Repository Variable** named **`PAWVIA_API_URL`**
   - Value: `https://<your-backend-host>/api` *(no trailing slash, must use HTTPS)*
2. Open **Settings → Pages**:
   - Under **Build and deployment → Source**, select **GitHub Actions**.
3. Push to `main` (or open **Actions → Deploy PAWVIA Flutter Web to GitHub Pages → Run workflow**).
4. Once green, your app will be live at:
   ```text
   https://lokeshsanmoorthy-rgb.github.io/pawvia/
   ```

## Step 3: Localhost Development (Kept Separate from Production)

Backend (`http://localhost:8080`):
```powershell
$env:Path = 'C:\msys64\ucrt64\bin;' + $env:Path
cd backend
.\build\pawvia_server.exe 8080 pawvia.db
```

Flutter Web (`http://localhost:8085`):
```powershell
$env:Path = 'C:\src\flutter\bin;' + $env:Path
cd frontend
flutter run -d chrome --web-port 8085 --dart-define=API_BASE_URL=http://localhost:8080/api
```

Note: Do **not** run `git init` inside `C:\Users\Jana` — initialize Git strictly inside the `PAWVIA` directory:
```powershell
cd C:\Users\Jana\.gemini\antigravity\scratch\PAWVIA
git init -b main
git remote add origin https://github.com/lokeshsanmoorthy-rgb/pawvia.git
```
*(Review `git status` carefully before committing and pushing.)*
