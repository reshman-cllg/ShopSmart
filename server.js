/**
 * ShopSmart Local CGI Development & Preview Server
 * Zero-dependency Node.js bridge to execute C CGI executables and serve static assets.
 */

const http = require('http');
const fs = require('fs');
const path = require('path');
const { spawn } = require('child_process');

const PORT = process.env.PORT || 8080;
const ROOT = __dirname;
// Prefer shop.exe on Windows; fall back to shop.cgi (the binary built by `make` on Linux/macOS).
const CGI_EXE = (() => {
    const exe = path.join(ROOT, 'cgi-bin', 'shop.exe');
    const cgi = path.join(ROOT, 'cgi-bin', 'shop.cgi');
    if (process.platform === 'win32' && fs.existsSync(exe)) return exe;
    if (fs.existsSync(cgi)) return cgi;
    return exe;
})();

const MIME_TYPES = {
    '.html': 'text/html; charset=UTF-8',
    '.css': 'text/css; charset=UTF-8',
    '.js': 'application/javascript; charset=UTF-8',
    '.json': 'application/json',
    '.png': 'image/png',
    '.jpg': 'image/jpeg',
    '.jpeg': 'image/jpeg',
    '.gif': 'image/gif',
    '.svg': 'image/svg+xml',
    '.ico': 'image/x-icon'
};

function serveStatic(req, res, filePath) {
    fs.stat(filePath, (err, stats) => {
        if (err || !stats.isFile()) {
            res.writeHead(404, { 'Content-Type': 'text/plain' });
            res.end('404 Not Found: ' + req.url);
            return;
        }

        const ext = path.extname(filePath).toLowerCase();
        const contentType = MIME_TYPES[ext] || 'application/octet-stream';
        res.writeHead(200, { 'Content-Type': contentType });
        fs.createReadStream(filePath).pipe(res);
    });
}

const server = http.createServer((req, res) => {
    const parsedUrl = new URL(req.url, `http://localhost:${PORT}`);
    const pathname = parsedUrl.pathname;

    // Root redirect to CGI home
    if (pathname === '/' || pathname === '/index.html') {
        res.writeHead(302, { 'Location': '/cgi-bin/shop.cgi?action=home' });
        res.end();
        return;
    }

    // Static assets
    if (pathname.startsWith('/frontend/') || pathname.startsWith('/assets/')) {
        const safePath = path.normalize(path.join(ROOT, pathname));
        if (!safePath.startsWith(ROOT)) {
            res.writeHead(403, { 'Content-Type': 'text/plain' });
            res.end('Forbidden');
            return;
        }
        serveStatic(req, res, safePath);
        return;
    }

    // CGI Execution
    if (pathname.startsWith('/cgi-bin/')) {
        const env = {
            ...process.env,
            REQUEST_METHOD: req.method,
            QUERY_STRING: parsedUrl.search ? parsedUrl.search.substring(1) : '',
            CONTENT_LENGTH: req.headers['content-length'] || '',
            CONTENT_TYPE: req.headers['content-type'] || '',
            HTTP_COOKIE: req.headers['cookie'] || '',
            SERVER_PORT: String(PORT),
            SERVER_NAME: 'localhost',
            SERVER_PROTOCOL: 'HTTP/1.1',
            SCRIPT_NAME: '/cgi-bin/shop.cgi',
            PATH: `C:\\msys64\\ucrt64\\bin;${process.env.PATH}`
        };

        const child = spawn(CGI_EXE, [], {
            cwd: ROOT,
            env: env
        });

        // Collect request body for POST
        req.pipe(child.stdin);

        let stdoutChunks = [];
        let stderrChunks = [];

        child.stdout.on('data', chunk => stdoutChunks.push(chunk));
        child.stderr.on('data', chunk => stderrChunks.push(chunk));

        child.on('close', code => {
            if (code !== 0 && stdoutChunks.length === 0) {
                const errMsg = Buffer.concat(stderrChunks).toString();
                res.writeHead(500, { 'Content-Type': 'text/plain' });
                res.end(`CGI Error (Exit Code ${code}):\n${errMsg}`);
                return;
            }

            const rawOutput = Buffer.concat(stdoutChunks);
            // Search for header delimiter \r\n\r\n or \n\n
            let headerEndIndex = rawOutput.indexOf('\r\n\r\n');
            let delimiterLength = 4;
            if (headerEndIndex === -1) {
                headerEndIndex = rawOutput.indexOf('\n\n');
                delimiterLength = 2;
            }

            if (headerEndIndex === -1) {
                // No headers found, emit as raw HTML
                res.writeHead(200, { 'Content-Type': 'text/html; charset=UTF-8' });
                res.end(rawOutput);
                return;
            }

            const headerText = rawOutput.slice(0, headerEndIndex).toString('utf-8');
            const bodyBuffer = rawOutput.slice(headerEndIndex + delimiterLength);

            const headers = {};
            const setCookies = [];
            let statusCode = 200;

            const headerLines = headerText.split(/\r?\n/);
            for (const line of headerLines) {
                const colonIdx = line.indexOf(':');
                if (colonIdx > 0) {
                    const key = line.substring(0, colonIdx).trim().toLowerCase();
                    const val = line.substring(colonIdx + 1).trim();

                    if (key === 'set-cookie') {
                        setCookies.push(val);
                    } else if (key === 'location') {
                        headers['Location'] = val;
                        statusCode = 302;
                    } else if (key === 'status') {
                        const parsedStatus = parseInt(val, 10);
                        if (!isNaN(parsedStatus)) statusCode = parsedStatus;
                    } else {
                        headers[key] = val;
                    }
                }
            }

            if (setCookies.length > 0) {
                headers['Set-Cookie'] = setCookies;
            }

            res.writeHead(statusCode, headers);
            res.end(bodyBuffer);
        });

        child.on('error', err => {
            res.writeHead(500, { 'Content-Type': 'text/plain' });
            res.end('Failed to spawn CGI executable: ' + err.message);
        });

        return;
    }

    // Default 404
    res.writeHead(404, { 'Content-Type': 'text/plain' });
    res.end('Route Not Found: ' + pathname);
});

server.listen(PORT, '0.0.0.0', () => {
    console.log(`====================================================`);
    console.log(` ShopSmart Live Server Running!`);
    console.log(` URL: http://localhost:${PORT}/cgi-bin/shop.cgi`);
    console.log(`====================================================`);
});
