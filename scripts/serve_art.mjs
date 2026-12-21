#!/usr/bin/env node
// Serve only generated art previews on this computer; no builds or file writes.
import http from 'node:http';
import {readFile} from 'node:fs/promises';
import {fileURLToPath} from 'node:url';

const portIndex = process.argv.indexOf('--port');
const port = portIndex >= 0 ? Number(process.argv[portIndex + 1]) : 8071;
if (!Number.isInteger(port) || port < 1 || port > 65535) throw new Error('Invalid port');
const root = new URL('../build/', import.meta.url);
const routes = new Map([
  ['/card-menu', ['card-menu/index.html', 'text/html; charset=utf-8']],
  ['/card-menu/app.mjs', ['card-menu/app.mjs', 'text/javascript; charset=utf-8']],
  ['/card-menu/model.mjs', ['card-menu/model.mjs', 'text/javascript; charset=utf-8']],
  ['/card-menu/data.json', ['card-menu/data.json', 'application/json']],
  ['/card-menu/card_face.png', ['card-menu/card_face.png', 'image/png']],
  ['/card-menu/card_back.png', ['card-menu/card_back.png', 'image/png']],
  ['/card-menu/card_icons.png', ['card-menu/card_icons.png', 'image/png']],
  ['/card-menu/font.png', ['card-menu/font.png', 'image/png']],
  ['/card-menu/font_mask.png', ['card-menu/font_mask.png', 'image/png']],
  ['/card-menu/background.png', ['card-menu/background.png', 'image/png']],
  ['/cards', ['card-art/index.html', 'text/html; charset=utf-8']],
  ['/cards/gallery.png', ['card-art/gallery.png', 'image/png']],
  ['/cards/reveal.gif', ['card-art/reveal.gif', 'image/gif']],
  ['/cards/card_back.png', ['card-art/card_back.png', 'image/png']],
  ['/cards/card_face.png', ['card-art/card_face.png', 'image/png']],
  ['/cards/card_icons.png', ['card-art/card_icons.png', 'image/png']],
  ['/cards/background.png', ['card-art/background.png', 'image/png']],
  ['/run', ['vertical-run-art/index.html', 'text/html; charset=utf-8']],
  ['/run/vertical.gif', ['vertical-run-art/run.gif', 'image/gif']],
  ['/feedback', ['feedback-art/index.html', 'text/html; charset=utf-8']],
  ['/feedback.gif', ['feedback-art/feedback.gif', 'image/gif']],
  ['/feedback/slow.gif', ['feedback-art/feedback-slow.gif', 'image/gif']],
  ['/feedback/kills.gif', ['feedback-art/feedback-kills.gif', 'image/gif']],
  ['/feedback/states.png', ['feedback-art/states.png', 'image/png']],
  ['/feedback/hero.png', ['feedback-art/hero.png', 'image/png']],
  ['/combo', ['combo-art/index.html', 'text/html; charset=utf-8']],
  ['/combo.gif', ['combo-art/combo.gif', 'image/gif']],
  ['/combo/jump.gif', ['combo-art/combo-jump.gif', 'image/gif']],
  ['/combo/cyclone.gif', ['combo-art/combo-chain-cyclone.gif', 'image/gif']],
  ['/combo/chain.gif', ['combo-art/combo-chain.gif', 'image/gif']],
  ['/combo/slow.gif', ['combo-art/combo-slow.gif', 'image/gif']],
  ['/combo/body.gif', ['combo-art/combo-body.gif', 'image/gif']],
  ['/combo/poses.png', ['combo-art/spin-poses.png', 'image/png']],
  ['/combo/contact.png', ['combo-art/combo-contact.png', 'image/png']],
  ['/combo/raw', ['combo-art/review.html', 'text/html; charset=utf-8']],
  ['/fall', ['fall-art/index.html', 'text/html; charset=utf-8']],
  ['/fall.gif', ['fall-art/fall.gif', 'image/gif']],
  ['/fall/poses', ['fall-art/review.html', 'text/html; charset=utf-8']],
  ['/boss', ['boss-art/thornhide/index.html', 'text/html; charset=utf-8']],
  ['/boss/poses', ['boss-art/thornhide/review.html', 'text/html; charset=utf-8']],
  ['/boss/motion.gif', ['boss-art/thornhide/motion.gif', 'image/gif']],
  ['/boss/lineup.png', ['boss-art/thornhide/lineup.png', 'image/png']],
  ['/', ['hero-art-cyan/review.html', 'text/html; charset=utf-8']],
  ['/cyan', ['hero-art-cyan/review.html', 'text/html; charset=utf-8']],
  ['/dark', ['hero-art/review.html', 'text/html; charset=utf-8']],
  ['/motion.gif', ['hero-art-cyan/motion.gif', 'image/gif']],
  ['/attack', ['attack-art/review.html', 'text/html; charset=utf-8']],
  ['/attack.gif', ['attack-art/attack.gif', 'image/gif']],
  ['/attack/tiers', ['attack-art/tiers.html', 'text/html; charset=utf-8']],
  ['/attack/tiers.gif', ['attack-art/tiers.gif', 'image/gif']],
  ['/angles', ['isometric-angles/review.html', 'text/html; charset=utf-8']],
  ['/angles.gif', ['isometric-angles/angles.gif', 'image/gif']],
  ['/throw', ['throw-art/index.html', 'text/html; charset=utf-8']],
  ['/throw/poses', ['throw-art/review.html', 'text/html; charset=utf-8']],
  ['/throw.gif', ['throw-art/throw.gif', 'image/gif']],
  ['/enemies', ['enemy-art/index.html', 'text/html; charset=utf-8']],
  ['/enemies/hound', ['enemy-art/hound/review.html', 'text/html; charset=utf-8']],
  ['/enemies/wisp', ['enemy-art/wisp/review.html', 'text/html; charset=utf-8']],
  ['/enemies/glob', ['enemy-art/glob/review.html', 'text/html; charset=utf-8']],
  ['/enemies/bramble', ['enemy-art/bramble/review.html', 'text/html; charset=utf-8']],
  ['/enemies/mauler', ['enemy-art/mauler/review.html', 'text/html; charset=utf-8']],
  ['/enemies/hurler', ['enemy-art/hurler/review.html', 'text/html; charset=utf-8']],
  ['/enemies/hound.gif', ['enemy-art/hound/motion.gif', 'image/gif']],
  ['/enemies/wisp.gif', ['enemy-art/wisp/motion.gif', 'image/gif']],
  ['/enemies/glob.gif', ['enemy-art/glob/motion.gif', 'image/gif']],
  ['/enemies/bramble.gif', ['enemy-art/bramble/motion.gif', 'image/gif']],
  ['/enemies/mauler.gif', ['enemy-art/mauler/motion.gif', 'image/gif']],
  ['/enemies/hurler.gif', ['enemy-art/hurler/motion.gif', 'image/gif']],
  ['/enemies/lineup.png', ['enemy-art/lineup.png', 'image/png']],
]);
const server = http.createServer(async (req, res) => {
  const pathname = new URL(req.url, 'http://localhost').pathname;
  if (req.method !== 'GET' && req.method !== 'HEAD') {
    res.writeHead(405, {Allow:'GET, HEAD'});res.end();return;
  }
  if (pathname === '/health') {
    res.writeHead(200, {'Content-Type':'application/json'});
    res.end(JSON.stringify({app:'death-of-fire-art-preview'}));return;
  }
  const route = routes.get(pathname);
  if (!route) {res.writeHead(404);res.end('Not found');return;}
  try {
    const data = await readFile(fileURLToPath(new URL(route[0], root)));
    res.writeHead(200, {'Content-Type':route[1], 'Cache-Control':'no-store', 'X-Content-Type-Options':'nosniff'});
    res.end(req.method === 'HEAD' ? undefined : data);
  } catch {
    res.writeHead(503, {'Content-Type':'text/plain; charset=utf-8'});
    res.end('Preview not generated. Run npm run art:hero:cyan (or npm run art:hero for /dark), then reload.');
  }
});
server.on('error', error => {console.error(`Art preview: ${error.message}`);process.exitCode=1;});
server.listen(port, '127.0.0.1', () => console.log(`Art preview: http://127.0.0.1:${port}/`));
