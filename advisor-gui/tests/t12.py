import asyncio
from playwright.async_api import async_playwright
async def main():
    async with async_playwright() as p:
        br = await p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--no-sandbox'])
        pg = await br.new_page(viewport={'width':1000,'height':800}); errs=[]; pg.on('pageerror', lambda e: errs.append(str(e)))
        await pg.goto('file:///home/claude/dp/gui/Digit-Party-Advisor.html')
        async def vals(): return await pg.input_value('#cur'), await pg.input_value('#nxt')
        await pg.keyboard.press('Enter'); print('after Enter 1 (cur,nxt):', await vals())
        await pg.keyboard.press('Enter'); print('after Enter 2:', await vals())
        await pg.wait_for_function("document.getElementById('rec').textContent.startsWith('Place')", timeout=30000)
        print(await pg.inner_text('#rec'))
        await pg.keyboard.press('Enter'); print('after placing best:', await vals(), await pg.input_value('#bstr'))
        await pg.keyboard.press('Enter'); print('Enter on empty next:', await vals())
        await pg.wait_for_function("document.getElementById('rec').textContent.startsWith('Place')", timeout=30000)
        print(await pg.inner_text('#rec'))
        # button works too, and plays several moves
        for i in range(6):
            await pg.keyboard.press('Enter'); await pg.wait_for_timeout(200)
            await pg.keyboard.press('Enter')
            await pg.wait_for_function("document.getElementById('rec').textContent.startsWith('Place') || document.getElementById('rec').textContent.startsWith('Game')", timeout=60000)
        print(await pg.input_value('#bstr'), await vals())
        await pg.click('#rnd'); print('after button:', await vals(), 'errors', errs); await br.close()
asyncio.run(main())
