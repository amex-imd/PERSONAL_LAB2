
#ifndef __IMD_PARALLEL_H__
#define __IMD_PARALLEL_H__

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <thread>
#include <vector>

/// Для многопоточного выполнения независимых задач и циклов

namespace IMD {

    // Размер квадратного тайла при разбиении изображения
    constexpr int TILE_SIZE = 32;

    // Возвращает количество аппаратных потоков, доступных процессору
    inline unsigned int hardwareThreadCount()
    {
        unsigned int count = std::thread::hardware_concurrency();

        // Если количество потоков определить не удалось, используем один
        return count == 0 ? 1 : count;
    }

    // Параллельно выполняет count задач с использованием requestedWorkers потоков
    // Function — функция обработки одной задачи
    template<typename Function>
    void parallelFor(size_t count, size_t requestedWorkers, Function function)
    {
        // Если задач нет, выполнение не требуется
        if (count == 0) return;

        // Определяем количество рабочих потоков:
        // - не меньше одного;
        // - не больше количества задач;
        // - не больше запрошенного количества потоков
        size_t workerCount = std::min(count, std::max<size_t>(1, requestedWorkers));

        // Если нужен только один поток, выполняем обычный последовательный цикл
        if (workerCount == 1) {
            for (size_t i(0); i < count; ++i)
                function(i, 0); // Передаём индекс задачи и индекс рабочего потока
            return;
        }

        // Общий атомарный счётчик следующей задачи
        // Каждый поток получает уникальный индекс и увеличивает счётчик
        std::atomic<size_t> nextIndex(0);

        // Контейнер для созданных рабочих потоков
        std::vector<std::thread> workers;
        workers.reserve(workerCount); // Заранее выделяем память под потоки

        // Создаём рабочие потоки
        for (size_t workerIndex = 0; workerIndex < workerCount; ++workerIndex) {

            // Каждый поток получает собственный индекс workerIndex
            // Ссылки позволяют потокам обращаться к общим счётчику и функции
            workers.emplace_back([&, workerIndex]() {

                while (true) {

                    // Атомарно получаем индекс следующей задачи
                    size_t index = nextIndex.fetch_add(1, std::memory_order_relaxed);

                    // Если все задачи уже распределены, завершаем поток
                    if (index >= count) break;

                    // Выполняем полученную задачу
                    // index — индекс задачи
                    // workerIndex — индекс текущего рабочего потока
                    function(index, workerIndex);
                }
            });
        }

        for (auto& worker : workers)
            worker.join();
    }

}

#endif
