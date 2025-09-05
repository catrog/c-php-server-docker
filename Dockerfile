# Use this for Apple Silicon Macs
FROM --platform=linux/amd64 ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

# Install dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    gcc \
    make \
    curl \
    && rm -rf /var/lib/apt/lists/*

# Set working directory
WORKDIR /app

# Copy source code
COPY . .

# Compile the server and make sure it exists
RUN gcc -Wall -Wextra -o server server.c && \
    chmod +x server && \
    ls -la server  # Verify the file exists

# Expose port
EXPOSE 8080

# Run the server
CMD ["./server"]
