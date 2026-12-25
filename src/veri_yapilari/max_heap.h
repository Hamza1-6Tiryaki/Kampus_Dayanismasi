#pragma once

#include <cstddef>
#include <cstdint>

namespace kampus::veri {

struct HeapOgesi {
    int oncelik;
    std::uint32_t id;
};

class MaxHeap {
private:
    HeapOgesi* ogeler_;
    std::size_t boyut_;
    std::size_t kapasite_;

    void yerDegistir(std::size_t ilk, std::size_t ikinci) noexcept;
    void yukariCik(std::size_t sira) noexcept;
    void asagiIn(std::size_t sira) noexcept;
    void kapasiteyiBuyut();

public:
    MaxHeap() noexcept;
    ~MaxHeap();

    MaxHeap(const MaxHeap& diger);
    MaxHeap& operator=(const MaxHeap& diger);

    MaxHeap(MaxHeap&& diger) noexcept;
    MaxHeap& operator=(MaxHeap&& diger) noexcept;

    bool ekle(int oncelik, std::uint32_t id);
    bool ekle(const HeapOgesi& oge);
    bool ust(HeapOgesi& oge) const;
    bool cikarMax(HeapOgesi& oge);
    bool bosMu() const noexcept;
    std::size_t boyut() const noexcept;
    std::size_t kapasite() const noexcept;
    void temizle() noexcept;
};

class MinHeap {
private:
    HeapOgesi* ogeler_;
    std::size_t boyut_;
    std::size_t kapasite_;

    void yerDegistir(std::size_t ilk, std::size_t ikinci) noexcept;
    void yukariCik(std::size_t sira) noexcept;
    void asagiIn(std::size_t sira) noexcept;
    void kapasiteyiBuyut();

public:
    MinHeap() noexcept;
    ~MinHeap();

    MinHeap(const MinHeap& diger);
    MinHeap& operator=(const MinHeap& diger);

    MinHeap(MinHeap&& diger) noexcept;
    MinHeap& operator=(MinHeap&& diger) noexcept;

    bool ekle(int oncelik, std::uint32_t id);
    bool ekle(const HeapOgesi& oge);
    bool ust(HeapOgesi& oge) const;
    bool cikarMin(HeapOgesi& oge);
    bool bosMu() const noexcept;
    std::size_t boyut() const noexcept;
    std::size_t kapasite() const noexcept;
    void temizle() noexcept;
};

}
