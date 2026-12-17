import asyncio, time
from playwright.async_api import async_playwright
async def main():
    async with async_playwright() as p:
        br = await p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--no-sandbox'])
        pg = await br.new_page(viewport={'width':1000,'height':800}); errs=[]; pg.on('pageerror', lambda e: errs.append(str(e)))
        await pg.goto('file:///home/claude/dp/gui/Digit-Party-Advisor.html')
        async def ready(): await pg.wait_for_function("document.getElementById('rec').textContent.startsWith('Place')", timeout=60000)
        async def show(tag):
            print(tag, '|', await pg.inner_text('#rec'), '|', (await pg.inner_text('#sub')).replace('\n',' '))
        await pg.fill('#cur','8'); await pg.fill('#nxt','8'); t=time.time(); await ready(); await show('first move 8 8 (%.2fs)'%(time.time()-t))
        # play it, then second move
        await pg.keyboard.press('Enter') if False else None
        await pg.click('#placeBest')
        await pg.wait_for_timeout(300); print('board', await pg.input_value('#bstr'), 'cur/nxt', await pg.input_value('#cur'), await pg.input_value('#nxt'))
        await pg.fill('#nxt','3'); t=time.time(); await ready(); await show('second move (%.2fs)'%(time.time()-t))
        rows=await pg.inner_text('table'); print(rows[:300])
        # third move: not in the book
        await pg.click('#placeBest')
        await pg.wait_for_timeout(300); await pg.fill('#nxt','5'); t=time.time(); await ready(); await show('third move (%.2fs)'%(time.time()-t))
        print('errors', errs)
        await br.close()
asyncio.run(main())
