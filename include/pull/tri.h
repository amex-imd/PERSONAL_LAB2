#ifndef __IMD_TRI_H__
#define __IMD_TRI_H__

#include "consts/consts.h"

#include <array>
#include <cstddef>
#include <vector>

namespace IMD {

    class Tri {
    public:
        std::array<size_t, 3> v = {INVALID_INDEX, INVALID_INDEX, INVALID_INDEX}; // Индексы вершин
        std::array<size_t, 3> vn = {INVALID_INDEX, INVALID_INDEX, INVALID_INDEX}; // Индексы нормалей
        std::array<size_t, 3> vt = {INVALID_INDEX, INVALID_INDEX, INVALID_INDEX}; // Индексы текстурных координат
        size_t m = INVALID_INDEX; // Индекс материала
        size_t objIdx = INVALID_INDEX; // Индекс на метаданные объекта
        std::vector<size_t> grps; // Индекс на группы
        size_t smthGrp = INVALID_INDEX; // Индекс на группу сглаживания
        Tri() = default;
    };
}

#endif