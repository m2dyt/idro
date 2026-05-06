#pragma once

#include "ITape.hpp"
#include <functional>
#include <memory>
#include <string>

/**
 * @brief Алгоритм внешней сортировки данных с входной ленты на выходную.
 *
 * Реализует двухфазный Balanced 2-Way External Merge Sort:
 *   Фаза 1 — чтение блоков из входной ленты, сортировка в ОЗУ,
 *             запись начальных серий поочерёдно на две временные ленты.
 *   Фаза 2 — многократное слияние пар лент до получения одной
 *             отсортированной последовательности.
 *
 * Потребление ОЗУ не превышает chunkSize * sizeof(int32_t) байт.
 */
class TapeSorter {
public:
    /// Фабрика: принимает путь к файлу, возвращает новую пустую ленту.
    using TapeFactory = std::function<std::unique_ptr<ITape>(const std::string&)>;

    /**
     * @param input      Входная лента (должна быть перемотана в начало)
     * @param output     Выходная лента
     * @param chunkSize  Максимальное число элементов, загружаемых в ОЗУ
     * @param tmpDir     Директория для временных файлов
     * @param factory    Функция создания временных лент
     */
    TapeSorter(ITape& input, ITape& output,
               std::size_t chunkSize,
               const std::string& tmpDir,
               TapeFactory factory);

    /// Выполнить сортировку.
    void sort();

private:
    /// Фаза 1: создать начальные серии на tapeA и tapeB.
    /// Возвращает {элементов на A, элементов на B}.
    std::pair<std::size_t, std::size_t> makeRuns(ITape& tapeA, ITape& tapeB);

    /// Один проход слияния: (srcA, srcB) → (dstA, dstB).
    /// Возвращает {элементов на dstA, элементов на dstB}.
    std::pair<std::size_t, std::size_t> mergePass(
        ITape& srcA, std::size_t elemsA,
        ITape& srcB, std::size_t elemsB,
        ITape& dstA, ITape& dstB,
        std::size_t runSize);

    /// Слить одну пару серий из srcA и srcB в dst.
    void mergePair(ITape& srcA, std::size_t& remA,
                   ITape& srcB, std::size_t& remB,
                   ITape& dst);

    /// Скопировать все элементы ленты src на выходную ленту.
    void copyToOutput(ITape& src, std::size_t count);

    ITape&      input_;
    ITape&      output_;
    std::size_t chunkSize_;
    std::string tmpDir_;
    TapeFactory factory_;
};
