FROM ubuntu:22.04 AS builder
RUN apt-get update && apt-get install -y build-essential cmake
WORKDIR /app
COPY . .
RUN rm -rf build && cmake -B build && cmake --build build

FROM ubuntu:22.04
WORKDIR /app
COPY --from=builder /app/build/dns_resolver .
CMD ["./dns_resolver"]