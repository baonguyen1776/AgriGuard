import { spawn, execSync } from "node:child_process";
import { randomUUID } from "node:crypto";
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

// 2. Mỗi lần chạy dùng flows.json trong repo; sao lưu bản Deploy cục bộ nếu khác.
function syncFlows() {
  const source = fs.readFileSync(seedFlows);
  let nodes;
  try {
    nodes = JSON.parse(source.toString("utf8"));
  } catch {
    throw new Error("node-red/flows.json không phải JSON hợp lệ.");
  }
  const validNode = (node) => typeof node?.id === "string" && node.id.trim()
    && typeof node.type === "string" && node.type.trim();
  if (!Array.isArray(nodes) || !nodes.length || !nodes.every(validNode)
      || new Set(nodes.map((node) => node.id)).size !== nodes.length) {
    throw new Error("node-red/flows.json phải là mảng node không rỗng, có type và id duy nhất.");
  }

  const previous = fs.existsSync(runtimeFlows) ? fs.readFileSync(runtimeFlows) : null;
  if (previous?.equals(source)) return;

  const prefix = runtimeFlows + "." + randomUUID();
  const options = { flag: "wx", mode: 0o600 };
  if (previous) {
    const backup = prefix + ".bak";
    fs.writeFileSync(backup, previous, options);
    console.log("[AgriGuard] Đã sao lưu flow cục bộ:", backup);
  }
  const temp = prefix + ".tmp";
  try {
    fs.writeFileSync(temp, source, options);
    fs.renameSync(temp, runtimeFlows);
  } catch (error) {
    if (error.code !== "EEXIST") fs.rmSync(temp, { force: true });
    throw error;
  }
  console.log("[AgriGuard] Đã đồng bộ node-red/flows.json vào .runtime/");
}

const setupOnly = process.argv.includes("--setup-only");
if (!setupOnly || !fs.existsSync(runtimeFlows)) syncFlows();
if (setupOnly) {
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
