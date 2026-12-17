import asyncio, sys
from playwright.async_api import async_playwright
async def main():
    async with async_playwright() as p:
        br = await p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--no-sandbox'])
        pg = await br.new_page(viewport={'width':1000,'height':800})
        errs=[]; pg.on('pageerror', lambda e: errs.append(str(e))); pg.on('console', lambda m: errs.append(m.text) if m.type=='error' else None)
        await pg.goto('file:///home/claude/dp/gui/Digit-Party-Advisor.html')
        await pg.keyboard.type('8')
        await pg.keyboard.type('2')
        await pg.wait_for_function("document.getElementById('sub').textContent.includes('simulated') ", timeout=30000)
        await pg.wait_for_timeout(9000)
        print(await pg.inner_text('#rec'), '|', await pg.inner_text('#sub'))
        print(await pg.inner_text('#alts'))
        await pg.screenshot(path='s1.png')
        await pg.keyboard.press('Enter')       # place best
        await pg.keyboard.type('6')            # next digit
        await pg.wait_for_function("document.getElementById('rec').textContent.startsWith('Place')", timeout=30000)
        await pg.wait_for_timeout(3000)
        print(await pg.inner_text('#rec'), '|', await pg.inner_text('#stats'))
        print(await pg.input_value('#bstr'))
        # edit mode: load late-game board via board string and check exact
        await pg.fill('#bstr','21663226.455..7499.849988'); await pg.press('#bstr','Enter')
        await pg.fill('#cur','4'); await pg.fill('#nxt','8')
        await pg.wait_for_function("document.getElementById('sub').textContent.includes('exact')", timeout=30000)
        print(await pg.inner_text('#rec'), '|', await pg.inner_text('#sub'))
        print(await pg.inner_text('#alts'))
        await pg.screenshot(path='s2.png')
        print('errors:', errs)
        await br.close()
asyncio.run(main())
