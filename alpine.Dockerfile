FROM alpine

RUN apk add --no-cache gcc cmake make musl-dev linux-headers

COPY . /c89stringutils

WORKDIR /c89stringutils

RUN cmake -DCMAKE_BUILD_TYPE="Debug" \
          -DBUILD_TESTING=ON \
          -DC89STRINGUTILS_BUILD_TESTING=ON \
          -S . -B build && \
    cmake --build build

CMD cd build && ctest .
