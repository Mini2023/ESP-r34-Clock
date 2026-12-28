// Smoke-test the actual staged Pages site. No network or physical serial port.
const {chromium} = require('playwright')
const assert = require('node:assert/strict')
const fs = require('node:fs')
const path = require('node:path')

async function test() {
  const browser = await chromium.launch({executablePath:process.env.CHROMIUM, chromiumSandbox:true})
  try {
    const page = await browser.newPage()
    const base = 'https://mini2023.github.io/ESP-r34-Clock/'
    const errors = []
    page.on('pageerror', err => errors.push(err))
    await page.route('**/*', route => {
      const url = route.request().url()
      assert(url.startsWith(base), url)
      return route.fulfill({path:'dist/pages/' + (url.slice(base.length) || 'index.html')})
    })
    await page.addInitScript(() => {
      Object.defineProperty(navigator, 'serial', {value:{
        requestPort: async () => ({
          readable:new ReadableStream(), writable:new WritableStream(),
          async open() {}, async close() {}
        })
      }})
    })
    await page.goto(base)
    const button = page.getByRole('button', {name:'Install ESP-r34-Clock'})
    await button.waitFor()
    for (const width of [320, 390, 768, 1280]) {
      await page.setViewportSize({width, height:850})
      assert(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth))
    }

    const manifest = await page.evaluate(async () => {
      const url = document.querySelector('esp-web-install-button').getAttribute('manifest')
      return (await fetch(url)).json()
    })
    assert.equal(await page.locator('#version').textContent(), 'Firmware v' + manifest.version)
    const parts = manifest.builds[0].parts
    assert.deepEqual(parts.map(p => p.offset), [0x1000, 0x8000, 0xe000, 0x10000])
    for (const part of parts) {
      const url = new URL(part.path, base)
      const [response] = await Promise.all([
        page.waitForResponse(url.href), page.evaluate(url => fetch(url).then(r => r.ok), url.href)
      ])
      assert.deepEqual(await response.body(), fs.readFileSync('dist/release/' + path.basename(part.path)))
    }

    // Stop at the real ESP Web Tools erase prompt, before any flash operation.
    await button.click()
    const dialog = page.locator('ewt-install-dialog')
    await dialog.getByText('Install ESP-r34-Clock', {exact:true}).click()
    const erase = dialog.locator('ew-checkbox')
    await erase.waitFor()
    assert.equal(await erase.evaluate(el => el.checked), false)
    assert.deepEqual(errors, [])
    console.log('PASS flasher layout, project URLs, all four binaries and unchecked erase prompt')
  } finally {
    await browser.close()
  }
}
test().catch(err => { console.error(err); process.exitCode = 1 })
