FROM gcc:13 AS build
WORKDIR /app
COPY *.h server.cpp ./
RUN g++ -std=c++17 -O2 -pthread -static server.cpp -o server

FROM debian:bookworm-slim
WORKDIR /app
COPY --from=build /app/server .
COPY web ./web
COPY data ./data
ENV HOST=0.0.0.0 PORT=8080
CMD ["./server"]
