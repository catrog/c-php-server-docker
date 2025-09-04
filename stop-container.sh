#!/bin/bash
echo "Stopping and removing container..."
docker rm -f my-c-server 2>/dev/null && echo "Container removed" || echo "No container found"

echo "Cleaning up..."
docker system prune -f

echo "Cleanup complete!"
