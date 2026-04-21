#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <random>
#include <algorithm>

// --- OHLC Data Structure (Candlesticks) ---
struct OHLC {
    float open, high, low, close;
};

// --- Individual Stock Object ---
struct Stock {
    std::string symbol;
    float currentPrice;
    float volatility;
    int sharesOwned;
    float totalInvested;
    
    std::vector<OHLC> history;
    OHLC currentBar;
    int ticksInCurrentBar;

    Stock(std::string sym, float startPrice, float vol) 
        : symbol(sym), currentPrice(startPrice), volatility(vol), sharesOwned(0), totalInvested(0), ticksInCurrentBar(0) {
        currentBar = {startPrice, startPrice, startPrice, startPrice};
    }
};

// --- Market Engine ---
class MarketEngine {
private:
    std::mt19937 generator;

public:
    std::vector<Stock> watchlist;
    const int TICKS_PER_BAR = 10; // How many price updates form one candlestick

    MarketEngine() : generator(std::random_device{}()) {
        watchlist.push_back(Stock("NIFTY 50", 22050.0f, 15.0f));
        watchlist.push_back(Stock("SENSEX", 72400.0f, 40.0f));
        watchlist.push_back(Stock("RELIANCE", 2950.0f, 4.5f));
        watchlist.push_back(Stock("HDFCBANK", 1430.0f, 2.8f));
        watchlist.push_back(Stock("INFY", 1480.0f, 3.0f));
        watchlist.push_back(Stock("TCS", 3900.0f, 5.0f));
    }

    void tickAll() {
        for (auto& stock : watchlist) {
            // Random walk
            std::normal_distribution<float> dist(0.0f, stock.volatility);
            stock.currentPrice += dist(generator);
            if (stock.currentPrice < 1.0f) stock.currentPrice = 1.0f;

            // Update Current Candlestick
            stock.currentBar.close = stock.currentPrice;
            if (stock.currentPrice > stock.currentBar.high) stock.currentBar.high = stock.currentPrice;
            if (stock.currentPrice < stock.currentBar.low) stock.currentBar.low = stock.currentPrice;

            stock.ticksInCurrentBar++;

            // Finish bar and start a new one
            if (stock.ticksInCurrentBar >= TICKS_PER_BAR) {
                stock.history.push_back(stock.currentBar);
                
                // Keep chart history manageable for the screen width
                if (stock.history.size() > 60) stock.history.erase(stock.history.begin());

                stock.currentBar = {stock.currentPrice, stock.currentPrice, stock.currentPrice, stock.currentPrice};
                stock.ticksInCurrentBar = 0;
            }
        }
    }
};

int main() {
    const int width = 1280;
    const int height = 720;
    sf::RenderWindow window(sf::VideoMode(width, height), "C++ Native Pro Terminal");
    window.setFramerateLimit(60);

    sf::Font font;
    if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf")) return -1;

    MarketEngine market;
    sf::Clock clock;

    int activeIndex = 0; 
    float cashBalance = 100000.0f; 

    // --- UI Layout ---
    sf::RectangleShape sidebar(sf::Vector2f(350, height));
    sidebar.setPosition(width - 350, 0);
    sidebar.setFillColor(sf::Color(25, 25, 30));

    sf::RectangleShape topBar(sf::Vector2f(width, 60));
    topBar.setFillColor(sf::Color(15, 15, 18));

    // --- Trading Controls ---
    sf::RectangleShape buyBtn(sf::Vector2f(150, 50));
    buyBtn.setPosition(width - 330, height - 80);
    buyBtn.setFillColor(sf::Color(34, 139, 34)); 

    sf::RectangleShape sellBtn(sf::Vector2f(150, 50));
    sellBtn.setPosition(width - 170, height - 80);
    sellBtn.setFillColor(sf::Color(178, 34, 34)); 

    sf::Text buyText("BUY 5 QTY", font, 18);
    buyText.setPosition(width - 305, height - 65);
    
    sf::Text sellText("SELL 5 QTY", font, 18);
    sellText.setPosition(width - 145, height - 65);

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();

            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                // Windows DPI Fix
                sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
                sf::Vector2f mouse = window.mapPixelToCoords(pixelPos);

                // Check Watchlist Clicks
                for (size_t i = 0; i < market.watchlist.size(); ++i) {
                    sf::FloatRect rowBounds(width - 350, 80.0f + (i * 70.0f), 350, 60);
                    if (rowBounds.contains(mouse)) activeIndex = i;
                }

                // Trading Logic
                Stock& activeStock = market.watchlist[activeIndex];
                float tradeCost = activeStock.currentPrice * 5.0f; // Buying in batches of 5

                if (buyBtn.getGlobalBounds().contains(mouse) && cashBalance >= tradeCost) {
                    cashBalance -= tradeCost;
                    activeStock.sharesOwned += 5;
                    activeStock.totalInvested += tradeCost;
                }
                else if (sellBtn.getGlobalBounds().contains(mouse) && activeStock.sharesOwned >= 5) {
                    cashBalance += tradeCost;
                    activeStock.sharesOwned -= 5;
                    if (activeStock.sharesOwned == 0) activeStock.totalInvested = 0;
                    else activeStock.totalInvested -= (activeStock.totalInvested / (activeStock.sharesOwned + 5)) * 5; 
                }
            }
        }

        // Market Engine Tick (Runs fast to simulate high frequency data)
        if (clock.getElapsedTime().asMilliseconds() > 30) {
            market.tickAll();
            clock.restart();
        }

        // --- Calculate Live P&L ---
        float totalPortfolioValue = cashBalance;
        for (const auto& stock : market.watchlist) {
            totalPortfolioValue += (stock.sharesOwned * stock.currentPrice);
        }
        float netPnL = totalPortfolioValue - 100000.0f;

        // --- Rendering ---
        window.clear(sf::Color(18, 18, 22));
        window.draw(sidebar);
        window.draw(topBar);

        // 1. Draw Top Portfolio Bar
        std::stringstream topSS;
        topSS << "CASH: ₹" << std::fixed << std::setprecision(2) << cashBalance 
              << "    |    PORTFOLIO: ₹" << totalPortfolioValue 
              << "    |    LIVE P&L: ₹" << netPnL;
        sf::Text topText(topSS.str(), font, 20);
        topText.setPosition(20, 18);
        topText.setFillColor(netPnL >= 0 ? sf::Color(100, 255, 100) : sf::Color(255, 100, 100));
        window.draw(topText);

        // 2. Draw Watchlist
        sf::Text wlTitle("MARKET WATCH", font, 22);
        wlTitle.setPosition(width - 330, 20);
        wlTitle.setFillColor(sf::Color(180, 180, 200));
        window.draw(wlTitle);

        for (size_t i = 0; i < market.watchlist.size(); ++i) {
            float yPos = 80.0f + (i * 70.0f);
            
            if (i == activeIndex) {
                sf::RectangleShape highlight(sf::Vector2f(350, 70));
                highlight.setPosition(width - 350, yPos);
                highlight.setFillColor(sf::Color(45, 50, 60));
                window.draw(highlight);
            }

            sf::Text symText(market.watchlist[i].symbol, font, 22);
            symText.setPosition(width - 330, yPos + 10);
            
            std::stringstream pSS;
            pSS << std::fixed << std::setprecision(2) << market.watchlist[i].currentPrice;
            sf::Text priceText(pSS.str(), font, 22);
            priceText.setPosition(width - 150, yPos + 10);

            // Green if current close is higher than open, red otherwise
            if (market.watchlist[i].currentBar.close >= market.watchlist[i].currentBar.open) 
                priceText.setFillColor(sf::Color(100, 255, 100));
            else 
                priceText.setFillColor(sf::Color(255, 100, 100));

            // Position Tracker
            if (market.watchlist[i].sharesOwned > 0) {
                sf::Text posText(std::to_string(market.watchlist[i].sharesOwned) + " Qty", font, 14);
                posText.setPosition(width - 330, yPos + 40);
                posText.setFillColor(sf::Color(200, 150, 50));
                window.draw(posText);
            }

            window.draw(symText); window.draw(priceText);
        }

        // 3. Draw Candlestick Chart (Auto-Scaling)
        Stock& activeStock = market.watchlist[activeIndex];
        
        // Combine history and current live bar for scaling
        std::vector<OHLC> fullChart = activeStock.history;
        fullChart.push_back(activeStock.currentBar);

        if (fullChart.size() > 1) {
            float minPrice = fullChart[0].low;
            float maxPrice = fullChart[0].high;
            for (const auto& bar : fullChart) {
                if (bar.low < minPrice) minPrice = bar.low;
                if (bar.high > maxPrice) maxPrice = bar.high;
            }
            
            float priceRange = maxPrice - minPrice;
            if (priceRange < 1.0f) priceRange = 1.0f; 

            float chartWidth = width - 400.0f;
            float barSpacing = chartWidth / 60.0f; // Max 60 bars on screen
            float barWidth = barSpacing * 0.6f;

            // Draw each candlestick
            for (size_t i = 0; i < fullChart.size(); ++i) {
                OHLC bar = fullChart[i];
                float xPos = 50.0f + (i * barSpacing);

                // Math to map price to Y coordinates (Bottom is 600, Top is 150)
                auto mapY = [&](float price) {
                    float normalized = (price - minPrice) / priceRange;
                    return 600.0f - (normalized * 450.0f);
                };

                float yHigh = mapY(bar.high);
                float yLow = mapY(bar.low);
                float yOpen = mapY(bar.open);
                float yClose = mapY(bar.close);

                sf::Color candleColor = (bar.close >= bar.open) ? sf::Color(38, 166, 154) : sf::Color(239, 83, 80);

                // Draw Wick (Thin Line)
                sf::RectangleShape wick(sf::Vector2f(2.0f, yLow - yHigh));
                wick.setPosition(xPos + (barWidth / 2.0f) - 1.0f, yHigh);
                wick.setFillColor(candleColor);
                window.draw(wick);

                // Draw Body (Rectangle)
                float bodyTop = std::min(yOpen, yClose);
                float bodyHeight = std::max(2.0f, std::abs(yOpen - yClose)); // Ensure it's at least 2px tall so it shows up
                sf::RectangleShape body(sf::Vector2f(barWidth, bodyHeight));
                body.setPosition(xPos, bodyTop);
                body.setFillColor(candleColor);
                window.draw(body);
            }

            // Chart Title
            sf::Text chartTitle(activeStock.symbol + "  |  LIVE: " + std::to_string(activeStock.currentPrice), font, 28);
            chartTitle.setPosition(50, 80);
            window.draw(chartTitle);
        }

        // Draw Order Controls
        window.draw(buyBtn); window.draw(buyText);
        window.draw(sellBtn); window.draw(sellText);

        window.display();
    }

    return 0;
}