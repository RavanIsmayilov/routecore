FROM node:24-alpine AS web
WORKDIR /app/frontend
COPY frontend/package.json frontend/package-lock.json ./
RUN npm ci
COPY frontend ./
RUN npm run build

FROM ubuntu:24.04 AS engine
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates cmake g++ git make && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY CMakeLists.txt ./
COPY include include
COPY src src
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --parallel

FROM ubuntu:24.04
RUN apt-get update && apt-get install -y --no-install-recommends curl libstdc++6 && rm -rf /var/lib/apt/lists/* \
    && useradd --system --no-create-home routecore
COPY --from=engine /app/build/routecore /usr/local/bin/routecore
COPY --from=web /app/frontend/dist /srv/web
COPY examples/networks /srv/networks
USER routecore
EXPOSE 8080
HEALTHCHECK --interval=10s --timeout=3s CMD curl -fs http://127.0.0.1:8080/api/health || exit 1
CMD ["routecore", "serve", "--host", "0.0.0.0", "--port", "8080", "--web", "/srv/web", "--graph", "/srv/networks/harbor-city.json", "--backdrop", "/srv/networks/harbor-city.backdrop.json"]
