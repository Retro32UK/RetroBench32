// SPDX-License-Identifier: GPL-3.0-or-later
// Runs a benchmark disk in a Copperline web build under Node, as fast as it goes. Prints the results the disk sends to its
// serial port and, for each test, how long the computer needed for one emulated picture (at 50 Hz there are 20 ms).
// node host.mjs PKG MODEL KICKSTART ADF [SECONDS]      e.g.  node host.mjs ./pkg A1200 kick31.rom RetroBench32.adf
import fs from 'fs'; import path from 'path'; import { pathToFileURL } from 'url';
const [, , pkg, model, rom, adf, seconds = 600] = process.argv;
if (!adf) { console.log('node host.mjs PKG MODEL KICKSTART ADF [SECONDS]'); process.exit(1); }
const m = await import(pathToFileURL(path.resolve(pkg, 'copperline_web.js')));
await m.default({ module_or_path: fs.readFileSync(path.join(pkg, 'copperline_web_bg.wasm')) });
const e = new m.WebEmu(model, 'PAL', 1);
e.set_floppy_sounds?.(false); e.load_rom(fs.readFileSync(rom)); e.insert_floppy_writable(0, fs.readFileSync(adf), 'benchmark.adf');
e.set_floppy_speed(+(process.env.FLOPPY ?? 100));               // 100: the speed of a real drive; 800 loads faster
const latin = new TextDecoder('latin1'); let t = 0, line = '', host = 0, pictures = 0, all = 0, allPictures = 0, done = false, crashed = false, menu = 0; e.set_port_device(2, 'joystick');
const run = e.run_hidden ? (t) => e.run_hidden(t, 1) : (t) => e.run(t, 1);
while (!done && e.emulated_seconds() < +seconds) {
    if (menu && e.emulated_seconds() > menu) { const down = e.emulated_seconds() < menu + 0.3; e.set_joystick_port(2, false, false, false, false, down, false); if (!down) menu = 0; }       // run all tests
    t += 20; const a = performance.now(), n = run(t), d = performance.now() - a; host += d; all += d; pictures += n; allPictures += n; e.take_audio();
    for (const c of latin.decode(e.serial_take())) {
        if (c !== '\n') { line += c; continue; }
        line = line.trim();
        if (line.startsWith('#S')) { host = 0; pictures = 0; }
        else if (line === '#MENU') menu = e.emulated_seconds() + 0.5;
        else if (line === '#E') console.log(`      host: ${(host / pictures).toFixed(2)} ms a picture (${pictures} pictures)`);
        else if (line.startsWith('#DONE') || line.startsWith('#CRASH')) { console.log(line); done = true; crashed = line.startsWith('#CRASH'); }
        else if (line.startsWith('#')) console.log(line.slice(1));
        line = '';
    }
}
console.log(`all in all: ${(all / allPictures).toFixed(2)} ms a picture, ${allPictures} pictures`); process.exit(crashed ? 1 : 0);
