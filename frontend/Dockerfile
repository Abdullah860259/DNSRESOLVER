# Stage 1: Build static React/Vite bundle
FROM node:20-alpine AS builder
WORKDIR /app
COPY package*.json ./
RUN npm ci
COPY . .
RUN npm run build

# Stage 2: Serve static files & reverse proxy API via Caddy
FROM caddy:2-alpine
COPY --from=builder /app/dist /srv/frontend
COPY Caddyfile /etc/caddy/Caddyfile
EXPOSE 80 443