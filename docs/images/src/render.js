// npm i wavedrom onml json5 && node render.js spi_register.json5 > ../spi_register.svg
const fs = require('fs');
const wavedrom = require('wavedrom');
const onml = require('onml');
const JSON5 = require('json5');
const skin = require('wavedrom/skins/default.js');
const src = JSON5.parse(fs.readFileSync(process.argv[2], 'utf8'));
const svg = onml.stringify(wavedrom.renderAny(0, src, skin));
// white background: GitHub dark theme would hide black lines
process.stdout.write(svg.replace(/(<svg[^>]*>)/, '$1<rect width="100%" height="100%" fill="white"/>') + '\n');
