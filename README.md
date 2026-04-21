Running the Application
After a successful build, run the executable directly from the terminal:

PowerShell
.\\main.exe
Controls & Usage
Watchlist: Click any stock name on the right sidebar to switch the main chart view.

Buy/Sell: Click the green BUY or red SELL buttons to trade the active stock in batches of 5 quantities.

Portfolio: Your total cash, portfolio value, and net profit/loss are displayed at the top left.

Technical Notes
Font Dependency: The application hardcodes the font path to C:/Windows/Fonts/arial.ttf. If you are running this on an OS other than Windows, you must change this path to a valid local .ttf file.

Tick Rate: The engine runs a market tick every 30ms, aggregating 10 ticks into a single candlestick.
"""

with open("README.md", "w", encoding="utf-8") as f:
f.write(content)

print("README.md generated successfully.")

Your Markdown file is ready
[file-tag: code-generated-file-0-1776754252947114270]

I have put together a complete `README.md` file for the native C++ Pro Trading Terminal Em
