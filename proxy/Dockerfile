# Stage 1: Build TypeScript
FROM node:20-alpine AS builder

WORKDIR /app

# Copy package files and install all dependencies (including TypeScript)
COPY package*.json ./
RUN npm ci

# Copy source code and tsconfig, then compile
COPY . .
RUN npx tsc

# Stage 2: Production runtime
FROM node:20-alpine

WORKDIR /app

# Install only production dependencies (excludes @types/* and typescript)
COPY package*.json ./
RUN npm ci --omit=dev

# Copy compiled JavaScript from the builder stage
COPY --from=builder /app/dist ./dist

# Expose your proxy port
EXPOSE 3000
    
# Start the compiled server
CMD ["node", "dist/server.js"]