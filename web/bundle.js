const fs = require('fs');
const path = require('path');

const webDir = __dirname;
const rootDir = path.resolve(webDir, '..');
const classicPath = path.join(rootDir, 'firmware', 'cc2510', 'classic.h');
const fontLicensePath = path.join(rootDir, 'LICENSES', 'SIL-OFL-1.1.txt');

const classic = fs.readFileSync(classicPath, 'utf8');
const font = classic.split('calendar_font[]={')[1].split('}')[0].match(/[0-9]+/g).map(Number);
const bitmap = classic.split('={')[1].split('}')[0].match(/[0-9]+/g).map(Number);

const canvasPath = path.join(webDir, 'canvas.html');
const file = fs.readFileSync(canvasPath, 'utf8')
  .replace(/\/\*BITMAP\*\/\[.*?\]/, '/*BITMAP*/' + JSON.stringify(bitmap))
  .replace(/\/\*CALENDAR\*\/\[.*?\]/, '/*CALENDAR*/' + JSON.stringify(font));
fs.writeFileSync(canvasPath, file);

const out = file
  .replace('<script src="ink.js"></script>', () => '<script>' + fs.readFileSync(path.join(webDir, 'ink.js'), 'utf8') + '</script>')
  .replace('<script src="layout.js"></script>', () => '<script>' + fs.readFileSync(path.join(webDir, 'layout.js'), 'utf8') + '</script>')
  .replace('<script src="sky.js"></script>', () => '<script>' + fs.readFileSync(path.join(webDir, 'sky.js'), 'utf8') + '</script>')
  .replace('<script src="almanac.js"></script>', () => '<script>' + fs.readFileSync(path.join(webDir, 'almanac.js'), 'utf8') + '</script>')
  .replace('<script src="lunar.js"></script>', () => '<script>' + fs.readFileSync(path.join(webDir, 'lunar.js'), 'utf8') + '</script>')
  .replace('<script src="pixels.js"></script>', () => '<script>' + fs.readFileSync(path.join(webDir, 'pixels.js'), 'utf8') + '</script>')
  .replace('<script src="codec.js"></script>', () => '<script>' + fs.readFileSync(path.join(webDir, 'codec.js'), 'utf8') + '</script>')
  .replace('</html>', () => '<details><summary>字体许可 (SIL OFL 1.1)</summary><pre style="white-space:pre-wrap">' + fs.readFileSync(fontLicensePath, 'utf8').replaceAll('&', '&amp;').replaceAll('<', '&lt;') + '</pre></details></html>');

fs.writeFileSync(path.join(webDir, 'GU440.html'), out);
console.log('Bundled web/GU440.html (' + out.length + ' chars)');
