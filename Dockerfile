FROM ubuntu:22.04 AS builder
RUN apt-get update && apt-get install -y g++ libc6-dev && rm -rf /var/lib/apt/lists/*
WORKDIR /build
COPY src/schupy_fhe.h src/schupy_gate.h src/main.cpp ./
RUN g++ -std=c++17 -O3 -pthread -o schupy_server main.cpp -lm

FROM ubuntu:22.04
WORKDIR /app
COPY --from=builder /build/schupy_server .
EXPOSE 8095 8096
HEALTHCHECK --interval=10s --timeout=3s CMD /app/schupy_server --health-check || exit 1
ENTRYPOINT ["./schupy_server"]
