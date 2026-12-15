// Turns WebDAB.html into webpage.h, so the R4 WiFi can serve it.
// Run after editing the page:   node tools/make-webpage.mjs
import { readFileSync, writeFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { dirname, join } from "node:path";

const sketch = join(dirname(fileURLToPath(import.meta.url)), "..");
const html = readFileSync(join(sketch, "WebDAB.html"), "utf8");
if (html.includes(')HTML"')) throw new Error('The page must not contain )HTML"');

const out = `/*
  webpage.h - the WebDAB web page, built into the sketch.
  The UNO R4 WiFi sends this to your browser.

  Don't edit this file: it's made from WebDAB.html by tools/make-webpage.mjs.
  (WebDAB.html is the same page - open it from your computer to use USB.)
*/
#pragma once

const char WEBPAGE[] = R"HTML(${html})HTML";
`;
writeFileSync(join(sketch, "webpage.h"), out);
console.log(`webpage.h written (${html.length} bytes)`);
