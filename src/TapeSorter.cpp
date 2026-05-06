#include "TapeSorter.hpp"
#include <algorithm>
#include <vector>

// ---------------------------------------------------------------------------
TapeSorter::TapeSorter(ITape& input, ITape& output,
                         std::size_t chunkSize,
                         const std::string& tmpDir,
                         TapeFactory factory)
    : input_(input)
    , output_(output)
    , chunkSize_(chunkSize > 0 ? chunkSize : 1)
    , tmpDir_(tmpDir)
    , factory_(std::move(factory))
{}

// ---------------------------------------------------------------------------
// Вспомогательная функция: слить одну пару серий
//   srcA — лента А,  remA — сколько элементов взять из А (лимит серии)
//   srcB — лента Б,  remB — сколько элементов взять из Б (лимит серии)
//   dst  — лента назначения
// После вызова remA == 0, remB == 0.
// ---------------------------------------------------------------------------
void TapeSorter::mergePair(ITape& srcA, std::size_t& remA,
                            ITape& srcB, std::size_t& remB,
                            ITape& dst)
{
    bool hasA = (remA > 0) && !srcA.isEnd();
    bool hasB = (remB > 0) && !srcB.isEnd();

    int32_t valA = hasA ? srcA.read() : 0;
    int32_t valB = hasB ? srcB.read() : 0;

    while (hasA || hasB) {
        const bool takeA = hasA && (!hasB || valA <= valB);

        if (takeA) {
            dst.write(valA);
            dst.shiftForward();
            --remA;
            srcA.shiftForward();
            hasA = (remA > 0) && !srcA.isEnd();
            if (hasA) valA = srcA.read();
        } else {
            dst.write(valB);
            dst.shiftForward();
            --remB;
            srcB.shiftForward();
            hasB = (remB > 0) && !srcB.isEnd();
            if (hasB) valB = srcB.read();
        }
    }
    // После выхода remA == 0, remB == 0 (или лента закончилась раньше)
}

// ---------------------------------------------------------------------------
// Один проход слияния.
//   Серии на srcA и srcB имеют размер runSize (последняя — меньше).
//   Пары серий записываются поочерёдно на dstA и dstB.
//   Возвращает {число элементов на dstA, число элементов на dstB}.
// ---------------------------------------------------------------------------
std::pair<std::size_t, std::size_t>
TapeSorter::mergePass(ITape& srcA, std::size_t elemsA,
                       ITape& srcB, std::size_t elemsB,
                       ITape& dstA, ITape& dstB,
                       std::size_t runSize)
{
    std::size_t posA = 0, posB = 0;
    std::size_t writtenA = 0, writtenB = 0;
    bool toDstA = true;

    while (posA < elemsA) {
        // Размер текущей серии на A и B
        std::size_t curA = std::min(runSize, elemsA - posA);
        std::size_t curB = (posB < elemsB) ? std::min(runSize, elemsB - posB) : 0;

        const std::size_t totalPair = curA + curB;

        ITape& dst = toDstA ? dstA : dstB;
        mergePair(srcA, curA, srcB, curB, dst);
        // После вызова curA == 0, curB == 0

        if (toDstA) writtenA += totalPair;
        else        writtenB += totalPair;

        posA += std::min(runSize, elemsA - posA); // сколько было взято из A
        posB += (posB < elemsB) ? std::min(runSize, elemsB - posB) : 0;
        toDstA = !toDstA;
    }
    return {writtenA, writtenB};
}

// ---------------------------------------------------------------------------
// Фаза 1: читаем блоки по chunkSize_, сортируем в памяти,
//         записываем серии поочерёдно на tapeA и tapeB.
// ---------------------------------------------------------------------------
std::pair<std::size_t, std::size_t>
TapeSorter::makeRuns(ITape& tapeA, ITape& tapeB)
{
    std::size_t elemsA = 0, elemsB = 0;
    bool toA = true;

    std::vector<int32_t> buf;
    buf.reserve(chunkSize_);

    while (!input_.isEnd()) {
        buf.clear();
        for (std::size_t i = 0; i < chunkSize_ && !input_.isEnd(); ++i) {
            buf.push_back(input_.read());
            input_.shiftForward();
        }
        std::sort(buf.begin(), buf.end());

        ITape& dst = toA ? tapeA : tapeB;
        for (auto v : buf) {
            dst.write(v);
            dst.shiftForward();
        }
        if (toA) elemsA += buf.size();
        else     elemsB += buf.size();

        toA = !toA;
    }
    return {elemsA, elemsB};
}

// ---------------------------------------------------------------------------
void TapeSorter::copyToOutput(ITape& src, std::size_t count)
{
    output_.rewind();
    for (std::size_t i = 0; i < count && !src.isEnd(); ++i) {
        output_.write(src.read());
        src.shiftForward();
        output_.shiftForward();
    }
}

// ---------------------------------------------------------------------------
// Главный метод
// ---------------------------------------------------------------------------
void TapeSorter::sort()
{
    const std::size_t total = input_.size();
    if (total == 0) return;

    input_.rewind();

    // ── Частный случай: всё помещается в ОЗУ ──────────────────────────────
    if (total <= chunkSize_) {
        std::vector<int32_t> buf;
        buf.reserve(total);
        while (!input_.isEnd()) {
            buf.push_back(input_.read());
            input_.shiftForward();
        }
        std::sort(buf.begin(), buf.end());
        output_.rewind();
        for (auto v : buf) {
            output_.write(v);
            output_.shiftForward();
        }
        return;
    }

    // ── Фаза 1: начальные серии ────────────────────────────────────────────
    // Используем 4 временные ленты (индексы 0-3), чередуем пары.
    // Пара «текущие src»: tapes[srcIdx], tapes[srcIdx+1]
    // Пара «текущие dst»: tapes[dstIdx], tapes[dstIdx+1]
    constexpr int NTAPES = 4;
    std::unique_ptr<ITape> tapes[NTAPES];
    const std::string names[NTAPES] = {
        tmpDir_ + "/tmp_0.bin",
        tmpDir_ + "/tmp_1.bin",
        tmpDir_ + "/tmp_2.bin",
        tmpDir_ + "/tmp_3.bin",
    };

    for (int i = 0; i < NTAPES; ++i)
        tapes[i] = factory_(names[i]);

    auto [elemsA, elemsB] = makeRuns(*tapes[0], *tapes[1]);

    if (elemsB == 0) {
        // Вся лента помещалась в одну серию (редкий случай при чётном разбиении)
        tapes[0]->rewind();
        copyToOutput(*tapes[0], elemsA);
        return;
    }

    // ── Фаза 2: итеративное слияние ────────────────────────────────────────
    int srcBase = 0; // индекс первой src-ленты в массиве (0 или 2)
    int dstBase = 2;
    std::size_t eA = elemsA, eB = elemsB;
    std::size_t runSize = chunkSize_;

    while (eB > 0) {
        tapes[srcBase    ]->rewind();
        tapes[srcBase + 1]->rewind();

        auto [nA, nB] = mergePass(
            *tapes[srcBase],     eA,
            *tapes[srcBase + 1], eB,
            *tapes[dstBase],
            *tapes[dstBase + 1],
            runSize);

        runSize *= 2;
        eA = nA;
        eB = nB;

        // Меняем src ↔ dst
        std::swap(srcBase, dstBase);

        // Пересоздаём ленты на позиции dstBase (они станут dst в следующем проходе)
        if (eB > 0) {
            tapes[dstBase    ] = factory_(names[dstBase    ]);
            tapes[dstBase + 1] = factory_(names[dstBase + 1]);
        }
    }

    // Весь результат сидит на tapes[srcBase]
    tapes[srcBase]->rewind();
    copyToOutput(*tapes[srcBase], eA);
}
