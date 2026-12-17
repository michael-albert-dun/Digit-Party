import asyncio
from playwright.async_api import async_playwright
async def main():
    async with async_playwright() as p:
        br = await p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--no-sandbox'])
        pg = await br.new_page(viewport={'width':1000,'height':800})
        errs=[]; pg.on('pageerror', lambda e: errs.append(str(e)))
        await pg.goto('file:///home/claude/dp/gui/Digit-Party-Advisor.html')
        await pg.click('#mEdit')
        cells = pg.locator('.cell')
        for idx,d in [(0,'9'),(1,'9'),(4,'2'),(20,'4')]:
            await cells.nth(idx).click(); await pg.keyboard.press(d)
        await cells.nth(20).click(); await pg.keyboard.press('Backspace')
        print(await pg.input_value('#bstr'))
        await pg.click('#mPlay')
        await pg.fill('#cur','9'); await pg.fill('#nxt','3')
        await pg.wait_for_function("document.getElementById('sub').textContent.includes('simulated')", timeout=30000)
        await pg.wait_for_timeout(2500)
        print(await pg.inner_text('#rec')); 
        await pg.locator('#alts tr.alt').nth(1).click()   # place an alternative
        print(await pg.input_value('#bstr'), '| cur', await pg.input_value('#cur'))
        await pg.click('#undo'); print(await pg.input_value('#bstr'), '| cur', await pg.input_value('#cur'), 'nxt', await pg.input_value('#nxt'))
        print('errors', errs); await br.close()
asyncio.run(main())
