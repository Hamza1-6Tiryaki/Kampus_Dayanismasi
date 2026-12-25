#pragma once

#include <cstddef>
#include <cstdint>

namespace kampus::veri {

struct ListeOgesi {
    std::uint32_t id;
    std::uint32_t veri;
};

class TekYonluListe {
private:
    struct Dugum {
        ListeOgesi oge;
        Dugum* sonraki;
        explicit Dugum(const ListeOgesi& deger);
    };

    Dugum* bas_;
    Dugum* son_;
    std::size_t boyut_;

public:
    TekYonluListe();
    TekYonluListe(const TekYonluListe& diger);
    TekYonluListe(TekYonluListe&& diger) noexcept;
    ~TekYonluListe();

    TekYonluListe& operator=(const TekYonluListe& diger);
    TekYonluListe& operator=(TekYonluListe&& diger) noexcept;

    bool basaEkle(const ListeOgesi& oge);
    bool sonaEkle(const ListeOgesi& oge);
    bool sil(std::uint32_t id);
    ListeOgesi* bul(std::uint32_t id);
    const ListeOgesi* bul(std::uint32_t id) const;
    std::size_t boyut() const;
    bool bosMu() const;
    void temizle();
    std::size_t diziyeKopyala(ListeOgesi* hedef, std::size_t kapasite) const;
};

class CiftYonluListe {
private:
    struct Dugum {
        ListeOgesi oge;
        Dugum* onceki;
        Dugum* sonraki;
        explicit Dugum(const ListeOgesi& deger);
    };

    Dugum* bas_;
    Dugum* son_;
    std::size_t boyut_;

public:
    CiftYonluListe();
    CiftYonluListe(const CiftYonluListe& diger);
    CiftYonluListe(CiftYonluListe&& diger) noexcept;
    ~CiftYonluListe();

    CiftYonluListe& operator=(const CiftYonluListe& diger);
    CiftYonluListe& operator=(CiftYonluListe&& diger) noexcept;

    bool basaEkle(const ListeOgesi& oge);
    bool sonaEkle(const ListeOgesi& oge);
    bool sil(std::uint32_t id);
    ListeOgesi* bul(std::uint32_t id);
    const ListeOgesi* bul(std::uint32_t id) const;
    std::size_t boyut() const;
    bool bosMu() const;
    void temizle();
    std::size_t ileriKopyala(ListeOgesi* hedef, std::size_t kapasite) const;
    std::size_t geriKopyala(ListeOgesi* hedef, std::size_t kapasite) const;
};

class DaireselListe {
private:
    struct Dugum {
        ListeOgesi oge;
        Dugum* sonraki;
        explicit Dugum(const ListeOgesi& deger);
    };

    Dugum* bas_;
    Dugum* son_;
    std::size_t boyut_;

public:
    DaireselListe();
    DaireselListe(const DaireselListe& diger);
    DaireselListe(DaireselListe&& diger) noexcept;
    ~DaireselListe();

    DaireselListe& operator=(const DaireselListe& diger);
    DaireselListe& operator=(DaireselListe&& diger) noexcept;

    bool basaEkle(const ListeOgesi& oge);
    bool sonaEkle(const ListeOgesi& oge);
    bool sil(std::uint32_t id);
    ListeOgesi* bul(std::uint32_t id);
    const ListeOgesi* bul(std::uint32_t id) const;
    std::size_t boyut() const;
    bool bosMu() const;
    void temizle();
    std::size_t diziyeKopyala(ListeOgesi* hedef, std::size_t kapasite) const;
};

}
