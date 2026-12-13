from threading import Thread
from urllib.request import urlopen
import json
from playwright.sync_api import sync_playwright, expect
import simulate

simulate.build()
with simulate.server(0) as app, sync_playwright() as pw:
    app.fixed = 3
    Thread(target=app.serve_forever, daemon=True).start()
    url = f"http://127.0.0.1:{app.server_port}"
    browser = pw.chromium.launch(channel="msedge", headless=True)
    page = browser.new_page(viewport={"width":1280,"height":800})
    errors = []
    page.on("pageerror", lambda e: errors.append(str(e)))
    page.goto(url)
    expect(page.locator("#state")).to_have_text("Not crying")
    expect(page.locator("#sim")).to_be_visible()
    expect(page.locator("#total")).to_have_text("0")
    assert page.locator(".stats").evaluate("e=>getComputedStyle(e).gridTemplateColumns.split(' ').length") == 4
    app.fixed = 10
    expect(page.locator("#state")).to_have_text("Baby crying")
    expect(page.locator("#rows tr")).to_have_count(1)
    expect(page.locator("#confidence")).to_have_text("94%")
    app.fixed = 33
    expect(page.locator("#state")).to_have_text("Not crying")
    expect(page.locator("#total")).to_have_text("2")
    expect(page.locator("#rows tr")).to_have_count(2)
    for path, length in [("status",1),("history",2)]:
        with urlopen(url+"/api/"+path) as r:
            data=json.load(r)
            assert len(data["events"])==length and data["simulation"] and data["session"]==2
    for width in (320,390,768):
        page.set_viewport_size({"width":width,"height":740})
        assert page.evaluate("document.documentElement.scrollWidth <= innerWidth"), width
    page.route("**/api/history",lambda route: route.abort())
    expect(page.locator("#link")).to_have_text("Disconnected")
    expect(page.locator("#rows tr")).to_have_count(0)
    page.unroute("**/api/history")
    expect(page.locator("#link")).to_have_text("Connected")
    with page.expect_request("**/api/history") as request:
        page.reload()
    assert "x-monitor-key" not in request.value.headers
    expect(page.locator("input")).to_have_count(0)
    expect(page.locator("#total")).to_have_text("2")
    page.route("**/api/history",lambda route: route.fulfill(json=dict(data,valid=0,simulation=1)))
    expect(page.locator("#state")).to_have_text("No reading")
    expect(page.locator("#link")).to_have_text("Connected")
    expect(page.locator("#confidence")).to_have_text("—")
    assert not errors, errors
    browser.close()
    app.shutdown()
    print("PASS assets, JSON, quiet/cry, history, responsive widths, disconnect and recovery, keyless reload and unavailable readings")
