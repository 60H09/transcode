CXX = g++
CXXFLAGS = -std=c++17 -Iinclude
LIBS = -lsqlite3 -lssl -lcrypto

SRC = src/*.cpp
OUT = transcoder 

all:
	$(CXX) $(CXXFLAGS) $(SRC) $(LIBS) -o $(OUT)

clean:
	rm -rf $(OUT) db processed
