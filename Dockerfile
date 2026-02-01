FROM ubuntu:22.04


RUN apt-get update && apt-get install -y \
    g++ \
    cmake \
    make \
    libboost-all-dev \
    libsqlite3-dev \
    && rm -rf /var/lib/apt/lists/*


WORKDIR /app


COPY . .


RUN rm -rf build && mkdir build && cd build && cmake .. && make


EXPOSE 18080


CMD ["./build/CppCacheDB"]