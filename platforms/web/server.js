const http = require("http");

const keepAliveInterval = 30000;
const maxBodySize = 4096;

const rooms = new Map();
const date = new Date();

function getTime() {
  date.setTime(Date.now());
  return date.toISOString();
}

const server = http.createServer((req, res) => {
  res.setHeader("Access-Control-Allow-Origin", "*");
  res.setHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  res.setHeader("Access-Control-Allow-Headers", "Content-Type");

  if (req.method === "OPTIONS") {
    res.writeHead(204);
    res.end();
    return;
  }

  const pathname = req.url.split("?")[0];
  const match = pathname.match(/^\/rooms\/(.+)\/?$/);

  if (!match) {
    res.writeHead(404);
    res.end("Not Found " + req.url);
    return;
  }

  const room = decodeURIComponent(match[1]);

  if (req.method === "GET") {
    res.writeHead(200, {
      "Content-Type": "text/event-stream",
      "Cache-Control": "no-cache",
      Connection: "keep-alive",
    });

    if (!rooms.has(room)) {
      rooms.set(room, new Set());
    }
    const clients = rooms.get(room);
    clients.add(res);

    const keepAlive = setInterval(() => res.write(":\n\n"), keepAliveInterval);

    req.setTimeout(0);
    req.on("close", () => {
      clearInterval(keepAlive);
      clients.delete(res);
      if (clients.size === 0) {
        rooms.delete(room);
      }
    });
  } else if (req.method === "POST") {
    let body = "";
    let aborted = false;
    req.on("data", (chunk) => {
      if (aborted) {
        return;
      }
      if (body.length + chunk.length > maxBodySize) {
        aborted = true;
        res.writeHead(413);
        res.end("Payload Too Large");
        req.destroy();
        return;
      }
      body += chunk;
    });
    req.on("end", () => {
      if (aborted) {
        return;
      }
      const clients = rooms.get(room);
      if (clients) {
        console.log(`${getTime()} publish ${clients.size} ${room} rooms=${rooms.size} origin=${req.headers.origin}`);
        for (let client of clients) {
          client.write(`data: ${body}\n\n`);
        }
      }
      res.writeHead(200);
      res.end("ok");
    });
  } else {
    res.writeHead(405);
    res.end("Method Not Allowed");
  }
});

const port = process.env.PORT || 3000;
server.listen(port, () => {
  console.log(`listening ${port}`);
});
