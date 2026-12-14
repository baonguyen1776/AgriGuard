import { spawn, execSync } from "node:child_process";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const baseDir = path.dirname(fileURLToPath(import.meta.url));
const runtimeDir = path.join(baseDir, ".runtime");
const runtimePkg = path.join(runtimeDir, "package.json");
const runtimeFlows = path.join(runtimeDir, "flows.json");
const seedFlows = path.join(baseDir, "flows.json");
const envPath = path.join(baseDir, ".env");

fs.mkdirSync(runtimeDir, { recursive: true });

// 1. Khởi tạo package.json và cài @flowfuse/node-red-dashboard@1.36.0 trong .runtime nếu chưa có
const dashboardModuleDir = path.join(runtimeDir, "node_modules", "@flowfuse", "node-red-dashboard");
if (!fs.existsSync(dashboardModuleDir)) {
  if (!fs.existsSync(runtimePkg)) {
    fs.writeFileSync(
      runtimePkg,
      JSON.stringify(
        {
          name: "agriguard-nodered-runtime",
          private: true,
          dependencies: { "@flowfuse/node-red-dashboard": "1.36.0" },
        },
        null,
        2
      ) + "\n"
    );
  }
  console.log("[AgriGuard] Đang cài @flowfuse/node-red-dashboard@1.36.0 vào node-red/.runtime ...");
  execSync("npm install", { cwd: runtimeDir, stdio: "inherit" });
}

// 2. Nếu lần đầu chạy chưa có flows.json trong .runtime thì chép bản chuẩn từ repo sang
if (!fs.existsSync(runtimeFlows) && fs.existsSync(seedFlows)) {
  fs.copyFileSync(seedFlows, runtimeFlows);
  console.log("[AgriGuard] Đã nạp flow tích hợp từ node-red/flows.json vào .runtime/");
}

if (process.argv.includes("--setup-only")) {
  console.log("[AgriGuard] Hoàn tất chuẩn bị môi trường Node-RED cục bộ!");
  process.exit(0);
}

// 3. Tự động đọc biến môi trường từ node-red/.env (chạy được trên cả macOS và Windows)
const childEnv = { ...process.env };
if (fs.existsSync(envPath)) {
  const lines = fs.readFileSync(envPath, "utf8").split(/\r?\n/);
  for (const raw of lines) {
    const line = raw.trim();
    if (!line || line.startsWith("#")) continue;
    const eqIdx = line.indexOf("=");
    if (eqIdx === -1) continue;
    const key = line.slice(0, eqIdx).trim();
    let val = line.slice(eqIdx + 1).trim();
    if ((val.startsWith('"') && val.endsWith('"')) || (val.startsWith("'") && val.endsWith("'"))) {
      val = val.slice(1, -1);
    }
    if (!(key in childEnv)) {
      childEnv[key] = val;
    }
  }
  console.log("[AgriGuard] Đã nạp biến môi trường từ node-red/.env");
}

// 4. Khởi chạy Node-RED tách biệt trong .runtime (không đụng bài Lab cũ trong ~/.node-red)
const cmd = process.platform === "win32" ? "node-red.cmd" : "node-red";
// Mặc định dùng RAM, chỉ lưu nhật ký sự kiện NC4/NC8 xuống đĩa.
const child = spawn(cmd, [
  "--userDir", runtimeDir,
  "-D", "contextStorage.agriguardMemory.module=memory",
  "-D", "contextStorage.agriguardEvents.module=localfilesystem",
  "-D", "contextStorage.agriguardEvents.config.base=agriguard-events",
  "-D", "contextStorage.agriguardEvents.config.flushInterval=5",
  "flows.json",
], {
  cwd: runtimeDir,
  env: childEnv,
  stdio: "inherit",
});

child.on("exit", (code) => process.exit(code ?? 0));
