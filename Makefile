INCLUDE_FILE = -I ./include -I /opt/homebrew/Cellar/cpp-httplib/0.26.0/include -I /usr/local/include
LINK_LIB = -L /usr/local/lib -lixwebsocket -lbcrypt -L /opt/homebrew/Cellar/zlib/1.2.13/lib -lz
FRAMEWORK = -framework CoreFoundation -framework Security

all:
	clang++ server.cpp -o server ${INCLUDE_FILE} ${LINK_LIB} ${FRAMEWORK}

clean:
	rm server client