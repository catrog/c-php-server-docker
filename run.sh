#!/bin/bash

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Project directory
PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PUBLIC_DIR="$PROJECT_DIR/public"

echo -e "${GREEN}=== C PHP Server Manager ===${NC}"

# Function to start everything
start_server() {
    echo -e "${YELLOW}Compiling server...${NC}"
    gcc -o server server.c
    if [ $? -ne 0 ]; then
        echo -e "${RED}Compilation failed!${NC}"
        return 1
    fi
    
    echo -e "${YELLOW}Starting PHP-FPM...${NC}"
    brew services start php 2>/dev/null || \
    sudo php-fpm -D || \
    echo -e "${YELLOW}PHP-FPM might already be running${NC}"
    
    echo -e "${YELLOW}Starting C server on port 8080...${NC}"
    ./server &
    SERVER_PID=$!
    echo $SERVER_PID > server.pid
    
    echo -e "${GREEN}Server started with PID: $SERVER_PID${NC}"
    echo -e "${GREEN}Visit: http://localhost:8080${NC}"
}

# Function to stop everything
stop_server() {
    echo -e "${YELLOW}Stopping services...${NC}"
    
    if [ -f server.pid ]; then
        kill $(cat server.pid) 2>/dev/null
        rm server.pid
        echo -e "${GREEN}C server stopped${NC}"
    fi
    
    brew services stop php 2>/dev/null || \
    sudo pkill php-fpm 2>/dev/null
    
    echo -e "${GREEN}All services stopped${NC}"
}

# Function to check status
status() {
    echo -e "${YELLOW}=== Current Status ===${NC}"
    
    if [ -f server.pid ] && kill -0 $(cat server.pid) 2>/dev/null; then
        echo -e "${GREEN}C server: RUNNING (PID: $(cat server.pid))${NC}"
    else
        echo -e "${RED}C server: STOPPED${NC}"
    fi
    
    if pgrep php-fpm >/dev/null; then
        echo -e "${GREEN}PHP-FPM: RUNNING${NC}"
    else
        echo -e "${RED}PHP-FPM: STOPPED${NC}"
    fi
    
    echo -e "Port 8080: $(netstat -an | grep ':8080' | grep 'LISTEN' >/dev/null && echo -e "${GREEN}IN USE${NC}" || echo -e "${RED}FREE${NC}")"
}

# Function to view logs in real-time
monitor() {
    echo -e "${YELLOW}Monitoring server output... (Ctrl+C to stop)${NC}"
    # We'll capture output from the server process
    tail -f server.log 2>/dev/null || echo -e "${YELLOW}No log file yet. Start the server first.${NC}"
}

# Function to test the server
test_server() {
    echo -e "${YELLOW}Testing server...${NC}"
    echo -e "Testing static HTML:"
    curl -s http://localhost:8080/ | head -5
    
    echo -e "\nTesting PHP:"
    curl -s http://localhost:8080/time.php | head -3
    
    echo -e "\n${GREEN}Test completed${NC}"
}

# Main menu
case "$1" in
    start)
        start_server
        ;;
    stop)
        stop_server
        ;;
    restart)
        stop_server
        sleep 2
        start_server
        ;;
    status)
        status
        ;;
    monitor|log)
        monitor
        ;;
    test)
        test_server
        ;;
    *)
        echo -e "Usage: $0 {start|stop|restart|status|monitor|test}"
        echo -e "  start   - Start all services"
        echo -e "  stop    - Stop all services"
        echo -e "  restart - Restart services"
        echo -e "  status  - Show current status"
        echo -e "  monitor - View server output"
        echo -e "  test    - Test the server"
        exit 1
        ;;
esac