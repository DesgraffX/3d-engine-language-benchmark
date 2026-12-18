// Serves the WASM benches and runs them one after another in Chrome.
const http = require("http");
const fs = require("fs");
const path = require("path");
const { spawn } = require("child_process");

const root = path.join(__dirname, "build");
const port = 8765;
const chrome = path.join(process.env.PROGRAMFILES || "C:\\Program Files", "Google", "Chrome", "Application", "chrome.exe");
const langs = process.argv.slice(2);
const queue = langs.length ? langs : ["cpp", "rust", "goose"];

const types = {
  ".html": "text/html",
  ".js": "text/javascript",
  ".wasm": "application/wasm",
  ".map": "application/json",
};

function serve() {
  return http.createServer((req, res) => {
    if (req.method === "POST" && req.url === "/log") {
      const chunks = [];
      req.on("data", (c) => chunks.push(c));
      req.on("end", () => {
        const line = Buffer.concat(chunks).toString("utf8");
        fs.appendFileSync(path.join(root, "live.log"), line + "\n");
        res.writeHead(204);
        res.end();
      });
      return;
    }
    const url = new URL(req.url, "http://127.0.0.1");
    let rel = decodeURIComponent(url.pathname);
    if (rel === "/") rel = "/index.html";
    const file = path.join(root, path.normalize(rel).replace(/^(\.\.[/\\])+/, ""));
    if (!file.startsWith(root)) {
      res.writeHead(403);
      res.end();
      return;
    }
    fs.readFile(file, (err, data) => {
      if (err) {
        res.writeHead(404);
        res.end("not found");
        return;
      }
      res.writeHead(200, { "Content-Type": types[path.extname(file)] || "application/octet-stream" });
      res.end(data);
    });
  });
}

function sleep(ms) {
  return new Promise((r) => setTimeout(r, ms));
}

function startSmi(logPath) {
  const ps = spawn(
    "powershell.exe",
    [
      "-NoProfile",
      "-Command",
      `$p='${logPath.replace(/'/g, "''")}'; while ($true) { nvidia-smi --query-gpu=utilization.gpu,power.draw,clocks.sm --format=csv,noheader,nounits | Out-File -FilePath $p -Append -Encoding utf8; Start-Sleep -Milliseconds 250 }`,
    ],
    { stdio: "ignore" }
  );
  return ps;
}

function launchChrome(lang, grid, sec) {
  const profile = path.join(require("os").tmpdir(), "cube-wasm-chrome-" + lang);
  fs.rmSync(profile, { recursive: true, force: true });
  const url = `http://127.0.0.1:${port}/index.html?lang=${lang}&grid=${grid}&sec=${sec}`;
  const args = [
    "--user-data-dir=" + profile,
    "--no-first-run",
    "--no-default-browser-check",
    "--disable-background-timer-throttling",
    "--disable-renderer-backgrounding",
    "--disable-backgrounding-occluded-windows",
    "--disable-features=CalculateNativeWinOcclusion",
    "--window-size=1400,900",
    "--window-position=60,40",
    url,
  ];
  return spawn(chrome, args, { stdio: "ignore" });
}

function killTree(child) {
  if (!child || !child.pid) return;
  try {
    spawn("taskkill", ["/PID", String(child.pid), "/T", "/F"], { stdio: "ignore" });
  } catch (e) {}
}

async function waitForBench(logPath, timeoutMs) {
  const t0 = Date.now();
  while (Date.now() - t0 < timeoutMs) {
    if (fs.existsSync(logPath)) {
      const text = fs.readFileSync(logPath, "utf8");
      if (text.includes("\nBENCH ") || text.startsWith("BENCH ") || text.includes("error:")) {
        return text;
      }
    }
    await sleep(200);
  }
  return fs.existsSync(logPath) ? fs.readFileSync(logPath, "utf8") : "";
}

async function runOne(lang, grid, sec) {
  const live = path.join(root, "live.log");
  const smi = path.join(root, lang + ".smi");
  fs.writeFileSync(live, "");
  fs.writeFileSync(smi, "");
  const sampler = startSmi(smi);
  const browser = launchChrome(lang, grid, sec);
  const text = await waitForBench(live, sec < 5 ? 60000 : 120000);
  await sleep(500);
  killTree(browser);
  killTree(sampler);
  await sleep(1500);
  const out = path.join(root, lang + ".log");
  fs.writeFileSync(out, text);
  const bench = (text.match(/BENCH .*/) || ["NO BENCH"])[0];
  console.log(bench);
  return text;
}

async function main() {
  const grid = process.env.GRID || "64";
  const sec = process.env.SEC || "10";
  const server = serve();
  await new Promise((r) => server.listen(port, "127.0.0.1", r));
  console.log("serving", root, "grid", grid, "sec", sec);
  for (let i = 0; i < queue.length; i++) {
    if (i > 0) await sleep(8000);
    console.log("---", queue[i], "---");
    await runOne(queue[i], grid, sec);
  }
  server.close();
  process.exit(0);
}

main().catch((err) => {
  console.error(err);
  process.exit(1);
});
