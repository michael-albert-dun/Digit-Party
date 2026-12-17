import asyncio, time
from playwright.async_api import async_playwright
async def main():
    async with async_playwright() as p:
        br = await p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--no-sandbox'])
        pg = await br.new_page(viewport={'width':1000,'height':800}); errs=[]; pg.on('pageerror', lambda e: errs.append(str(e)))
        await pg.goto('file:///home/claude/dp/gui/Digit-Party-Advisor.html')
        # 7-empty board (seed 2 style, slow case): construct by string
        B='21663'+'2.6..'+'55..7'+'.99.8'+'49988'   # 8 empties
        print('empties', B.count('.'))
        await pg.fill('#bstr',B); await pg.press('#bstr','Enter')
        await pg.fill('#cur','4'); await pg.fill('#nxt','8'); t0=time.time()
        await pg.wait_for_function("document.getElementById('sub').textContent.includes('simulated')", timeout=60000)
        print('first answer after %.1fs:'%(time.time()-t0), await pg.inner_text('#rec'), '|', await pg.inner_text('#sub'))
        await pg.wait_for_function("document.getElementById('sub').textContent.includes('exact') && !document.getElementById('sub').textContent.includes('estimate')", timeout=120000)
        print('exact after %.1fs:'%(time.time()-t0), await pg.inner_text('#rec'), '|', await pg.inner_text('#sub')); print(errs); await br.close()
asyncio.run(main())
