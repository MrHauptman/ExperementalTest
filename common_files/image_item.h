#pragma once
#include <vector>
#include <cstdint>
#include <random>
class Image{
public:
    static constexpr size_t WIDTH = 1024;
    static constexpr size_t HEIGHT = 768;
    static constexpr size_t MULTIPLIER = 8;
    static constexpr size_t TOTAL_BYTES = WIDTH*HEIGHT*MULTIPLIER;

    Image(){
        data_.resize(TOTAL_BYTES);
        whiteNoise();
    }
private:
    void whiteNoise()
    {
        size_t tileSize =16;
        for(size_t y =0; y< HEIGHT; y++){
            for(size_t x = 0; x<WIDTH; x++){
                size_t tileX = x / tileSize;
                size_t tileY = y / tileSize;
                size_t tileSum = tileX + tileY;
                size_t remainder = tileSum % 2;
                uint8_t colorValue;
                if(remainder ==0){
                    colorValue = 255;
                }
                else{
                    colorValue = 0;
                }
                size_t pixelStartIndex = (y*WIDTH+x)*MULTIPLIER;
                for(size_t byteOffset = 0; byteOffset < MULTIPLIER; ++byteOffset){
                    size_t currentByteIndex = pixelStartIndex + byteOffset;
                    data_[currentByteIndex] = colorValue;
                }

            }
        }
    }
    std::vector<uint8_t> data_;
};