import asyncio
from playwright.async_api import async_playwright
async def main():
    async with async_playwright() as p:
        br = await p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--no-sandbox'])
        pg = await br.new_page(viewport={'width':1000,'height':800}); errs=[]; pg.on('pageerror', lambda e: errs.append(str(e)))
        await pg.goto('file:///home/claude/dp/gui/Digit-Party-Advisor.html')
        async def vals(): return (await pg.input_value('#cur'), await pg.input_value('#nxt'))
        async def ready(): await pg.wait_for_function("document.getElementById('rec').textContent.startsWith('Place')", timeout=60000)
        await pg.keyboard.press('Enter'); await pg.keyboard.press('Enter'); await ready()
        played=[await vals()]
        for i in range(5):
            await pg.keyboard.press('Enter'); await pg.wait_for_timeout(150); await pg.keyboard.press('Enter'); await ready(); played.append(await vals())
        print('played pairs      :', played)
        b_end=await pg.input_value('#bstr')
        undone=[]
        for i in range(4):
            await pg.click('#undo'); undone.append(await vals())
        print('after 4 undos     :', undone)
        # replay with Enter (place best) -- digits should reappear in the same order
        replay=[]
        for i in range(4):
            await ready(); await pg.keyboard.press('Enter'); await pg.wait_for_timeout(150); replay.append(await vals())
        print('replayed pairs    :', replay)
        await ready()
        print('same board again  :', (await pg.input_value('#bstr'))==b_end)
        # undo twice then reroll: future lost
        await pg.click('#undo'); await pg.click('#undo'); before=await vals()
        await pg.click('#rnd'); after=await vals(); print('reroll next:', before,'->',after)
        await ready(); await pg.keyboard.press('Enter'); await pg.wait_for_timeout(150)
        print('after placing, next digit is', await vals(), '(was drawn fresh, not the undone ones)')
        print('errors', errs); await br.close()
asyncio.run(main())
