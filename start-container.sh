#!/bin/bash
# Stop and remove any existing container
docker rm -f my-c-server 2>/dev/null

# Build the image
docker build -t c-php-server .

# Run new container
docker run -d -p 8080:8080 -v $(pwd):/app --name my-c-server c-php-server

# Show status
echo "Container started! Use these commands:"
echo "  docker logs my-c-server     # View logs"
echo "  docker stop my-c-server     # Stop container"
echo "  docker exec -it my-c-server bash  # Get shell access"
