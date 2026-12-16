#pragma once

#include "../../ext/g_lib/util/util.hpp"

#define ACORN_DEBUG 1

namespace Acorn {

    inline std::atomic<bool> ERROR_FATAL = false;

    inline thread_local bool ERROR_FLAG = false;
    inline thread_local std::string ERROR_MSG = "";

    template<typename... Args>
    inline void throw_error(Args&&... args) {
        std::ostringstream oss;
        (oss << ... << args);
        ERROR_MSG = oss.str();
        ERROR_FLAG = true;
        print(red("ERROR: "),ERROR_MSG);
    }

    template<typename... Args>
    inline void append_error(Args&&... args) {
        std::ostringstream oss;
        (oss << ... << std::forward<Args>(args));
        ERROR_MSG+=yellow(" -> ")+oss.str();
        print(red("ERROR: "), oss.str());
    }
    
    #if ACORN_DEBUG
        #define DEBUG_ONLY(x) x
        #define CHECK_ERROR_VAL(value, ...)     \
            do {                                \
                if (ERROR_FLAG) {               \
                    ERROR_FLAG = false;         \
                    append_error(               \
                        __VA_ARGS__,            \
                        " [", strip_path(__FILE__), ":", __LINE__, "]" \
                    );                          \
                    ERROR_FLAG = true;          \
                    return value;               \
                }                               \
            } while (false)
    
        #define CHECK_ERROR(...)                \
            do {                                \
                if (ERROR_FLAG) {               \
                    ERROR_FLAG = false;         \
                    append_error(               \
                        __VA_ARGS__,            \
                        " [", strip_path(__FILE__), ":", __LINE__, "]" \
                    );                          \
                    ERROR_FLAG = true;          \
                    return;                     \
                }                               \
            } while (false)                     
    #else
        #define DEBUG_ONLY(x)
        #define CHECK_ERROR_VAL(value, ...)
        #define CHECK_ERROR(...)
    #endif

    inline uint32_t undefined_id = 0;
    inline uint32_t stages_id = 1;
    inline uint32_t ptr_id = 2; inline uint32_t prefix_ptr_id = 3; inline uint32_t suffix_ptr_id = 4;
    inline uint32_t string_id = 5; inline uint32_t prefix_string_id = 6; inline uint32_t suffix_string_id = 7;
    inline uint32_t int_id = 8; inline uint32_t prefix_int_id = 9; inline uint32_t suffix_int_id = 10;
    inline uint32_t float_id = 11; inline uint32_t prefix_float_id = 12; inline uint32_t suffix_float_id = 13;
    inline uint32_t bool_id = 14; inline uint32_t prefix_bool_id = 15; inline uint32_t suffix_bool_id = 16;
    inline uint32_t char_id = 17; inline uint32_t prefix_char_id = 18; inline uint32_t suffix_char_id = 19;
    inline uint32_t duck_id = 20; inline uint32_t prefix_duck_id = 21; inline uint32_t suffix_duck_id = 22;

    inline uint32_t mix32_final(uint32_t x) {
        x ^= x >> 16;
        x *= 0x85ebca6bU;
        x ^= x >> 13;
        x *= 0xc2b2ae35U;
        x ^= x >> 16;
        return x;
    }

    inline uint32_t hashBytes(const void* data, uint32_t size) {
        if(size==4) {return *(uint32_t*)data;}
        uint32_t hash = 5381;
        const uint8_t* bytes = (const uint8_t*)data;
        for(uint32_t i = 0; i < size; i++) {
            hash = ((hash << 5) + hash) + bytes[i];
        }
        hash = mix32_final(hash);
        return hash;
    }

    inline uint32_t derive_offset(void* storage, void* pointer) {return (uint64_t)pointer - (uint64_t)storage;}
    inline uint32_t derive_offset(void* storage, void* pointer, uint32_t width) {
        DEBUG_ONLY(
            if((uint64_t)pointer < (uint64_t)storage) {
                throw_error("derive_offset: pointer is before storage");
                return 0;
            }
            if(((uint64_t)pointer - (uint64_t)storage) % width != 0) {
                throw_error("derive_offset: byte offset not divisible by width");
                return 0;
            }
        )
        return derive_offset(storage, pointer) / width;
    }


    // struct Ptr {
    //     Ptr() {}
    //     Ptr(uint32_t _pool, uint32_t _idx, uint32_t _sidx, uint16_t _unit) : pool(_pool), idx(_idx), sidx(_sidx), unit(_unit) {}
    //     Ptr(uint32_t _pool, uint32_t _idx, uint32_t _sidx) : pool(_pool), idx(_idx), sidx(_sidx) {}
    //     uint32_t pool = 0; //Pool it's at
    //     uint32_t idx = 0; //Column
    //     uint32_t sidx = 0; //Row
        
    //     uint16_t unit = 0;

    //     inline bool operator==(const Ptr& other) const {return pool == other.pool && idx == other.idx && sidx == other.sidx;}
    //     inline bool operator!=(const Ptr& other) const {return !(*this == other);}
    // };


    // struct Ptr {
    //     Ptr(uint32_t _unit, uint32_t _pool, uint32_t _idx, uint32_t _sidx) {
    //         memset(this, 0, sizeof(Ptr));
    //         unit = _unit; pool = _pool; idx = _idx; sidx = _sidx;
    //     }
    //     Ptr(uint32_t _pool, uint32_t _idx, uint32_t _sidx) {
    //         memset(this, 0, sizeof(Ptr));
    //         pool = _pool; idx = _idx; sidx = _sidx;
    //     }
    //     Ptr(void* _cache, uint32_t _pool, uint32_t _idx, uint32_t _sidx) {
    //         memset(this, 0, sizeof(Ptr));
    //         pool = _pool; idx = _idx; sidx = _sidx;
    //         cache = _cache; cachelevel = 3;
    //     }
    //     Ptr(void* _cache, uint32_t _idx, uint32_t _sidx) {
    //         memset(this, 0, sizeof(Ptr));
    //         idx = _idx; sidx = _sidx;
    //         cache = _cache; cachelevel = 2;
    //     }
    //     Ptr(void* _cache, uint32_t _sidx) {
    //         memset(this, 0, sizeof(Ptr));
    //         sidx = _sidx;
    //         cache = _cache; cachelevel = 1;
    //     }
    //     Ptr() { memset(this, 0, sizeof(Ptr)); }

    //     uint8_t region;
    //     uint16_t zone;

    //     uint8_t cachelevel;
    //     union {
    //         struct { 
    //             uint32_t unit; 
    //             uint32_t device; 
    //         };
    //         void* cache;
    //     };

    //     uint32_t pool;
    //     uint32_t idx;
    //     uint32_t sidx;

    //     inline bool operator==(const Ptr& other) const {
    //         return pool == other.pool && idx == other.idx && sidx == other.sidx && 
    //             zone == other.zone && region == other.region &&
    //             cachelevel == other.cachelevel && 
    //             (cachelevel == 0 ? (unit == other.unit && device == other.device) : (cache == other.cache));
    //     }
    //     inline bool operator!=(const Ptr& other) const {return !(*this == other);}
    // };



    //Cachelevels
    //0=no cache (full resolution)
    //1=sidx valid, cache is a col
    //2=idx valid, cache is a ColCol
    //3=pool valid, cache is a ColColCol
    //4=subunit valid, cache is a PtrColColCol
    
    struct Ptr {
        Ptr(uint32_t _unit, uint32_t _subunit, uint32_t _pool, uint32_t _idx, uint32_t _sidx) {
            memset(this, 0, sizeof(Ptr));
            unit = _unit; subunit = _subunit; pool = _pool; idx = _idx; sidx = _sidx;
            specialization = 1;
        }
        Ptr(uint32_t _unit, uint32_t _pool, uint32_t _idx, uint32_t _sidx) {
            memset(this, 0, sizeof(Ptr));
            unit = _unit; pool = _pool; idx = _idx; sidx = _sidx;
            specialization = 1;
        }
        Ptr(uint32_t _pool, uint32_t _idx, uint32_t _sidx) {
            memset(this, 0, sizeof(Ptr));
            pool = _pool; idx = _idx; sidx = _sidx;
            specialization = 1;
        }
        Ptr(uint32_t _idx, uint32_t _sidx) {
            memset(this, 0, sizeof(Ptr));
            idx = _idx; sidx = _sidx;
            specialization = 1;
        }
        Ptr(uint32_t _sidx) {
            memset(this, 0, sizeof(Ptr));
            sidx = _sidx;
            specialization = 1;
        }
        Ptr(void* _cache, uint32_t _subunit, uint32_t _pool, uint32_t _idx, uint32_t _sidx) {
            memset(this, 0, sizeof(Ptr));
            subunit = _subunit; pool = _pool; idx = _idx; sidx = _sidx;
            cache = _cache; cachelevel = 4;
            specialization = 1;
        }
        Ptr(void* _cache, uint32_t _pool, uint32_t _idx, uint32_t _sidx) {
            memset(this, 0, sizeof(Ptr));
            pool = _pool; idx = _idx; sidx = _sidx;
            cache = _cache; cachelevel = 3;
            specialization = 1;
        }
        Ptr(void* _cache, uint32_t _idx, uint32_t _sidx) {
            memset(this, 0, sizeof(Ptr));
            idx = _idx; sidx = _sidx;
            cache = _cache; cachelevel = 2;
            specialization = 1;
        }
        Ptr(void* _cache, uint32_t _sidx) {
            memset(this, 0, sizeof(Ptr));
            sidx = _sidx;
            cache = _cache; cachelevel = 1;
            specialization = 1;
        }
        Ptr() { memset(this, 0, sizeof(Ptr)); specialization = 1;}
        Ptr(uint8_t spec) {memset(this, 0, sizeof(Ptr)); specialization = spec;}
        
        union {
            struct { 
                uint32_t region;
                uint32_t zone;
            };
            void* cache;
        };
        uint16_t gen;
        uint8_t specialization; 
        uint8_t cachelevel;
        uint32_t unit; 
        uint32_t subunit; 
        uint32_t pool;
        uint32_t idx;
        uint32_t sidx;

        inline bool operator==(const Ptr& other) const {
            if(cachelevel != other.cachelevel) return false;
            if(cachelevel != 0 && cache != other.cache) return false;
            if(specialization==0&&other.specialization!=0) {return false;}
            switch(cachelevel) {
                case 0:
                    if(region != other.region || zone != other.zone || unit != other.unit) return false;
                    [[fallthrough]];
                case 4:
                    if(subunit != other.subunit) return false;
                    [[fallthrough]];
                case 3:
                    if(pool != other.pool) return false;
                    [[fallthrough]];
                case 2:
                    if(idx != other.idx) return false;
                    [[fallthrough]];
                case 1:
                    return sidx == other.sidx;
                default:
                    return false;
            }
        }
        inline bool operator!=(const Ptr& other) const {return !(*this == other);}
        inline uint32_t& operator[](uint32_t field) {
            switch(field) {
                case 5: return unit;
                case 4: return subunit;
                case 3: return pool;
                case 2: return idx;
                case 1: return sidx;
                default: return sidx;
            }
        }
        uint32_t offset() {
            return 0; //Currently not doing anything, but for future metaprogramming, left as a stub so it's easy to add when space is found.
        }
        inline Ptr& make_owning() {if(specialization==1){specialization=2;} return *this;}
        inline Ptr& make_weak() {if(specialization==2){specialization=1;} return *this;}

        inline void normalize() {
            if(specialization!=0){specialization = 1;}
            if(cachelevel>0) {
                if(cachelevel > 0) {
                    for(uint8_t i=cachelevel+1;i<=5;i++) {
                        (*this)[i] = 0;
                    }
                }
            }
        }
    };
    static_assert(sizeof(Ptr)==32," Size of Ptr must be 32 for cross platform");

    inline const uint8_t _DEADSPEC = 0;
    inline bool is_live(Ptr p) {return (p.specialization!=_DEADSPEC);}
    inline bool is_owning(Ptr p) {return (p.specialization==2);}

    struct Ptr4 {
        Ptr4() {}
        Ptr4(uint32_t _midx, Ptr p) : midx(_midx), ptr(p) {}
        uint32_t midx = 0;
        Ptr ptr;
    };

    inline static const Ptr deadptr(_DEADSPEC);
    inline static Ptr dead_ref(_DEADSPEC);

    struct QCol {
        QCol() {}
        QCol(const QCol& o) {
            storage = nullptr;
            size = 0;
            capacity = 0;
            if(o.storage && o.size > 0) {
                resize(o.size);
                memcpy(storage, o.storage, o.size);
            }
        }
        QCol(QCol&& o) {
            storage = o.storage;
            size = o.size;
            capacity = o.capacity;
            o.storage = nullptr;
            o.size = 0;
            o.capacity = 0;
        }
        QCol& operator=(const QCol& o) {
            if(this == &o) return *this;
            if(storage) delete[] storage;
            size = o.size;
            capacity = o.capacity;
            if(o.storage && o.capacity > 0) {
                storage = new uint8_t[o.capacity];
                memcpy(storage, o.storage, o.size);
            } else {
                storage = nullptr;
            }
            return *this;
        }
        QCol& operator=(QCol&& o) {
            if(this == &o) return *this;
            if(storage) delete[] storage;
            storage = o.storage;
            size = o.size;
            capacity = o.capacity;
            o.storage = nullptr;
            o.size = 0;
            o.capacity = 0;
            return *this;
        }
        ~QCol() {
            if(storage) {
                delete[] storage;
                storage = nullptr;
            }
        }

        uint8_t* storage = nullptr;
        uint32_t size = 0;
        uint32_t capacity = 0;
        
        inline bool empty() {return size==0;}
        void reserve(uint32_t new_capacity) {
            if(new_capacity <= capacity) return;
            uint8_t* newPtr = new uint8_t[new_capacity];
            if(storage) memcpy(newPtr, storage, size);
            delete[] storage;
            storage = newPtr;
            capacity = new_capacity;
        }
        void resize(uint32_t new_size) {
            if (new_size > capacity) {
                reserve(new_size);
            }
            size = new_size;
        }
        void push(const void* element, uint32_t width) {
            uint32_t old_size = size;
            uint32_t new_size = size+width;
            if(new_size>=capacity) {
                reserve(new_size*2);
            }
            memcpy(&storage[old_size], element, width);
            size = new_size;
        }
        void push_default(uint32_t width) {
            size_t old_size = size;
            uint32_t new_size = size+width;
            if(new_size>=capacity) {
                reserve(new_size*2);
            }
            memset(&storage[old_size], 0, width);
            size = new_size;
        }
        void insert(uint32_t index, const void* element, uint32_t width) {
            uint32_t byte_pos = index * width;
            DEBUG_ONLY(if(byte_pos > size) {throw_error("QCol::insert index ",index," out of bounds for size ",size);return;})
            uint32_t new_size = size + width;
            if(new_size >= capacity) reserve(new_size * 2);
            memmove(&storage[byte_pos + width], &storage[byte_pos], size - byte_pos);
            memcpy(&storage[byte_pos], element, width);
            size = new_size;
        }
        void insert_default(uint32_t index, uint32_t width) {
            uint32_t byte_pos = index * width;
            DEBUG_ONLY(if(byte_pos > size) {throw_error("QCol::insert_default index ",index," out of bounds for size ",size);return;})
            uint32_t new_size = size + width;
            if(new_size >= capacity) reserve(new_size * 2);
            memmove(&storage[byte_pos + width], &storage[byte_pos], size - byte_pos);
            memset(&storage[byte_pos], 0, width);
            size = new_size;
        }
        inline void* qget(uint32_t offset) const {
            DEBUG_ONLY(if(offset>=size) {throw_error(red("col:qget "),"offset ",offset," out of bounds for size ",size);return nullptr;})
            return &storage[offset];
        }
        inline void* operator[](uint32_t index) {return qget(index);}
        inline void qset(uint32_t offset, const void* element, uint32_t width) {memcpy(&storage[offset], element, width);}
        void removeAt(uint32_t index, uint32_t width) {
            size_t byte_start = index * width;
            size_t bytes_to_move = size - byte_start - width;
            if(bytes_to_move > 0)
                memmove(&storage[byte_start], &storage[byte_start + width], bytes_to_move);
            size -= width;
        }
        void clear() {size = 0;}
        void pop(void* out, uint32_t width) {
            memcpy(out, qget((size/width - 1) * width), width);
            resize(size - width);
        }

        QCol take_range(uint32_t from, uint32_t to, uint32_t width) {
            uint32_t byte_from = from * width;
            uint32_t byte_to = to * width;
            uint32_t remove_size = byte_to - byte_from;
            QCol to_return; to_return.resize(remove_size);
            memcpy(to_return.storage, &storage[byte_from], remove_size);
            memmove(&storage[byte_from], &storage[byte_to], size - byte_to);
            size -= remove_size;
            return to_return;
        }
        QCol take(uint32_t index, uint32_t width) {
            return take_range(index, index+1, width);
        }
    };

    struct CCol {
        CCol() {}
        CCol(const CCol& o) {
            storage = nullptr;
            size = 0;
            hash = o.hash;
            index = o.index;
            tag = o.tag;
            if(o.storage && o.size > 0) {
                resize(o.size);
                memcpy(storage, o.storage, o.size);
            }
        }
        CCol(CCol&& o) {
            storage = o.storage;
            size = o.size;
            hash = o.hash;
            index = o.index;
            tag = o.tag;
            o.storage = nullptr;
            o.size = 0;
        }
        CCol& operator=(const CCol& o) {
            if(this == &o) return *this;
            if(storage) delete[] storage;
            size = o.size;
            hash = o.hash;
            index = o.index;
            tag = o.tag;
            if(o.storage && o.size > 0) {
                resize(o.size);
                memcpy(storage, o.storage, o.size);
            } else {
                storage = nullptr;
            }
            return *this;
        }
        CCol& operator=(CCol&& o) {
            if(this == &o) return *this;
            if(storage) delete[] storage;
            storage = o.storage;
            size = o.size;
            hash = o.hash;
            index = o.index;
            tag = o.tag;
            o.storage = nullptr;
            o.size = 0;
            return *this;
        }
        ~CCol() {
            if(storage) {
                delete[] storage;
                storage = nullptr;
            }
        }

        uint8_t* storage = nullptr;
        uint32_t size = 0;
        uint32_t tag = 0;
        uint32_t hash = 0;
        uint32_t index = 0;

        inline bool empty() {return size==0;}
        void resize(uint32_t new_size) {
            uint8_t* newPtr = new uint8_t[new_size];
            if(storage) {memcpy(newPtr, storage, std::min(size,new_size));}
            delete[] storage;
            storage = newPtr;
            size = new_size;
        }
        void set(const void* element) {memcpy(storage,element,size);}
        void store(const void* element, uint32_t element_size) {resize(element_size); set(element); hash = hashBytes(element,element_size);}
        void store(const void* element, uint32_t element_size, uint32_t element_tag) {store(element,element_size); tag = element_tag;}

        //Move tag initlization down into here and add string tag here too later, not doing it right now because I'll have enough breaking with just TCol
        CCol(const std::string& str) {store(str.data(),str.size());}

        template<typename T>
        T& retrieve() {return *(T*)storage;}
    };

    struct QString : QCol {
        QString() {}
        QString(QCol q) : QCol(q) {}
        QString(const QString& o) : QCol(o) {}
        QString(QString&& o) : QCol(std::move(o)) {}
        QString& operator=(const QString& o) {
            if(this == &o) return *this;
            QCol::operator=(o);
            return *this;
        }
        QString& operator=(QString&& o) {
            if(this == &o) return *this;
            QCol::operator=(std::move(o));
            return *this;
        }
        ~QString() {}
        
        char& at(uint32_t idx) {return *(char*)qget(idx);}
        char& operator[](uint32_t idx) {return *(char*)qget(idx);}
        void push(char c) {QCol::push((void*)&c,1);}
        uint32_t length() {return size;}

        void operator=(const std::string& s) {clear(); for(char c : s) push(c);}
        void operator=(const char* s) {clear(); while(*s) push(*s++);}
        bool operator==(const std::string& s) {
            if(size != s.length()) return false;
            return memcmp(storage, s.data(), size) == 0;
        }
        bool operator==(const char* s) {
            uint32_t len = strlen(s);
            if(size != len) return false;
            return memcmp(storage, s, size) == 0;
        }
        std::string to_std() {
            if(!storage) return "";
            return std::string((char*)storage, size);
        }
    };
    inline std::ostream& operator<<(std::ostream& os, QString& s) {
        if(s.storage) os.write((const char*)s.storage, s.size);
        return os;
    }



    enum class Spec : uint8_t {
        DEAD = 0, POD = 1, HETERO = 2, COL = 3, PTR_COL = 4, PTR = 5, OWN_PTR = 6
    };

    struct TCol : QCol {
        TCol() {}
        TCol(uint32_t _size) : element_size(_size) {}
        TCol(uint32_t _size, uint32_t _tag) : element_size(_size), tag(_tag) {}
        TCol(QCol q) : QCol(q) {}
        TCol(const TCol& o) : QCol(o) {
            specialization = o.specialization;
            form = o.form;
            element_size = o.element_size;
            tag = o.tag;
            hash = o.hash;
            index = o.index;
            cachelevel = o.cachelevel;
            gen = o.gen;
        }
        TCol(TCol&& o) : QCol(std::move(o)) {
            specialization = o.specialization;
            form = o.form;
            element_size = o.element_size;
            tag = o.tag;
            hash = o.hash;
            index = o.index;
            cachelevel = o.cachelevel;
            gen = o.gen;
        }
        TCol& operator=(TCol&& o) {
            if(this == &o) return *this;
            QCol::operator=(std::move(o));
            specialization = o.specialization;
            form = o.form;
            element_size = o.element_size;
            tag = o.tag;
            hash = o.hash;
            index = o.index;
            cachelevel = o.cachelevel;
            gen = o.gen;
            return *this;
        }
        TCol& operator=(const TCol& o) {
            if(this == &o) return *this;
            QCol::operator=(o);
            specialization = o.specialization;
            form = o.form;
            element_size = o.element_size;
            tag = o.tag;
            hash = o.hash;
            index = o.index;
            cachelevel = o.cachelevel;
            gen = o.gen;
            return *this;
        }
        Spec specialization = Spec::DEAD;
        uint8_t form = 0;
        uint32_t element_size = 1;
        uint32_t tag = 0;
        uint32_t hash = 0;
        uint32_t index = 0;
        uint8_t cachelevel = 0;
        uint16_t gen = 0;

        inline uint32_t length() const {if(element_size==0||size==0) {return 0;} else {return size / element_size;}}
        void push(const void* element) {
            DEBUG_ONLY(
            if(specialization==Spec::COL) {
                throw_error("TCol::push called on a COL specialization, use add() instead");
                return;
            })
            QCol::push(element,element_size);
        }
        void operator<<(const void* element) {push(element);}
        void push_default() {QCol::push_default(element_size);}
        void insert(uint32_t index, const void* element) {
            QCol::insert(index, element, element_size);
        }
        void insert_default(uint32_t index) {
            QCol::insert_default(index, element_size);
        }
        
        inline void* sget(uint32_t index) const {
            DEBUG_ONLY(if(index*element_size>=size) {throw_error(red("col:sget "),"index ",index," out of bounds for size ",size,", element size is ",element_size," tag is ",tag);return nullptr;})
            return &storage[index * element_size];
        }
        inline void set(uint32_t index, const void* element) {memcpy(&storage[index * element_size], element, element_size);}
        void removeAt(uint32_t index) {QCol::removeAt(index,element_size);}
        void pop(void* out) {QCol::pop(out,element_size);}
        QCol take(uint32_t index) {return QCol::take_range(index, index+1, element_size);}
        QCol take_range(uint32_t from, uint32_t to) {return QCol::take_range(from, to, element_size);}

        uint32_t indexof(void* pointer) {return derive_offset(storage,pointer,element_size);}
    };


    //Do not opperate on this like a normal QCol, it's meant to only ever be interacted with through a Col
    //Size = the count of occupied slots
    //Capacity = the total avaliable slots
    struct QCellCol : private QCol {
        QCellCol() {}
        QCellCol(QCol q) : QCol(q) {}
        QCellCol(const QCellCol& o) : QCol() {
            if(o.capacity > 0) {
                storage = new uint8_t[o.capacity*sizeof(CCol)];
                capacity = o.capacity;
                size = o.size;
                for(uint32_t i = 0; i < o.capacity; i++) {
                    if(o.get(i).storage) {
                        CCol copy(o.get(i)); 
                        memcpy(&storage[i*sizeof(CCol)],(void*)&copy,sizeof(CCol));
                        copy.storage = nullptr;
                    } else {
                        memset(&storage[i*sizeof(CCol)],0,sizeof(CCol));
                    }
                }
            }
        }
        QCellCol& operator=(QCellCol&& o) {
            if(this == &o) return *this;
            for(uint32_t i = 0; i < capacity; i++) get(i).~CCol();
            if(storage) delete[] storage;
            storage = o.storage;
            size = o.size;
            capacity = o.capacity;
            o.storage = nullptr;
            o.size = 0;
            o.capacity = 0;
            return *this;
        }
        QCellCol& operator=(const QCellCol& o) {
            if(this == &o) return *this;
            for(uint32_t i = 0; i < capacity; i++) get(i).~CCol();
            if(storage) delete[] storage;
            size = 0; capacity = 0;
            storage = nullptr;
            if(o.capacity > 0) {
                storage = new uint8_t[o.capacity*sizeof(CCol)];
                for(uint32_t i = 0; i < o.capacity; i++) {
                    if(o.get(i).storage) {
                        CCol copy(o.get(i)); 
                        memcpy(&storage[i*sizeof(CCol)],(void*)&copy,sizeof(CCol));
                        copy.storage = nullptr;
                    } else {
                        memset(&storage[i*sizeof(CCol)],0,sizeof(CCol));
                    }
                }
                capacity = o.capacity;
                size = o.size;
            }
            return *this;
        }
        ~QCellCol() {
            if(!storage) return;
            for(uint32_t i = 0; i < capacity; i++) {get(i).~CCol();}
        }
        uint32_t count() const {return size;}
        uint32_t length() const {return capacity;}
        void nullstorage() {storage = nullptr;}
        void clear() {
            for(uint32_t i = 0; i < capacity; i++) {get(i).~CCol();}
            delete[] storage;  // free the buffer once
            storage = nullptr;
            size = 0;
            capacity = 4;
            storage = new uint8_t[capacity*sizeof(CCol)];
            memset(storage, 0, capacity*sizeof(CCol));
        }
        bool empty() const {return size==0;}

        void rehash(uint32_t new_capacity) {
            uint32_t old_capacity = capacity;
            uint8_t* oldPtr = storage;
            uint8_t* newPtr = new uint8_t[new_capacity*sizeof(CCol)];
            memset(newPtr,0,new_capacity*sizeof(CCol));
            storage = newPtr;
            capacity = new_capacity;
            size = 0;
            for(uint32_t i=0;i<old_capacity;i++) {
                CCol& c = *(CCol*)(oldPtr+i*sizeof(CCol));
                if(c.storage) {
                    scan_for_slot(std::move(c));
                }
            }
            delete[] oldPtr;
        }
        void rehash() {
            rehash(capacity);
        }
        void grow() {
            rehash(capacity==0?4:capacity*2);
        }
        //Home = desired location in storage
        //Pos = current location in storage
        inline uint32_t cell_distance_from_home(uint32_t hash, uint32_t pos) {
            uint32_t home = hash%capacity;
            return (pos+capacity-home)%capacity;
        }
        uint32_t load_factor() {return (capacity==0?100:(size*100)/capacity);}
        void scan_for_slot(CCol c) {
            if(capacity==0||load_factor()>70) {
                grow(); 
                scan_for_slot(std::move(c));
                return;
            }
            uint32_t home = c.hash%capacity;
            uint32_t pos = home;
            uint32_t traversed = 0;

            while(traversed<capacity) {
                CCol& existing = get(pos);
                if(existing.storage==nullptr) {
                    size++;
                    memcpy(&storage[pos*sizeof(CCol)], (void*)&c, sizeof(CCol));
                    c.storage = nullptr;
                    return;
                }
                if(cell_distance_from_home(c.hash,pos)>cell_distance_from_home(existing.hash,pos)) {
                    CCol copy_of_existing = std::move(existing);
                    get(pos).~CCol();
                    memcpy(&storage[pos*sizeof(CCol)], (void*)&c, sizeof(CCol));
                    c.storage = nullptr;
                    scan_for_slot(std::move(copy_of_existing));
                    return;
                }
                traversed++;
                pos = (pos+1)%capacity;
            }
            throw_error("QCellCol corrupted: scan_for_slot traversed the entirety without finding any avaliable position "
            ,"this means either size or capacity was corrupted causing load_factor to never fire");
        }

        void set(uint32_t idx, CCol& c) {memcpy(&storage[idx*sizeof(CCol)],(void*)&c,sizeof(CCol)); c.storage = nullptr;}
        CCol& get(uint32_t idx) const {return *(CCol*)&storage[idx*sizeof(CCol)];}
        CCol& operator[](uint32_t idx) {return get(idx);}

        //Reverse lookup by index (linear scan)
        CCol* find_cell(uint32_t idx) {
            if(capacity == 0) return nullptr;
            for(int i=0;i<capacity;i++) {
                CCol& c = get(i);
                if(c.storage) {
                    if(c.index==idx) {return &c;}
                }
            }
            return nullptr;
        }
        uint32_t find_cell_idx(uint32_t idx) {
            CCol* c = find_cell(idx);
            if(c) {return derive_offset(storage, (void*)c, sizeof(CCol));}
            else {throw_error("QCellCol:find_cell_idx no cell was found for idx ",idx); return 0;}
        }

        CCol* getCellByHash(uint32_t h) {
            if(capacity == 0) return nullptr;
            uint32_t pos = h%capacity;
            uint32_t traversed = 0;
            while(traversed<capacity) {
                CCol& c = get(pos);
                if(!c.storage) {return nullptr;}
                if(c.hash==h) {return &c;}
                traversed++;
                pos = (pos+1)%capacity;
            }
            return nullptr;
        }

        CCol* find_cell(const void* key, uint32_t key_size) {
            if(capacity == 0) return nullptr;
            uint32_t h = hashBytes(key, key_size);
            uint32_t pos = h%capacity;
            uint32_t traversed = 0;
            while(traversed<capacity) {
                CCol& c = get(pos);
                if(!c.storage) {return nullptr;}
                if(c.hash==h&&c.size==key_size&&memcmp(c.storage, key, key_size)==0) {return &c;}
                traversed++;
                pos = (pos+1)%capacity;
            }
            return nullptr;
        }
        inline bool hasKey(const void* key, uint32_t key_size) {return find_cell(key, key_size)!=nullptr;}
        inline CCol& get(const void* key, uint32_t key_size) {
            CCol* cell = find_cell(key, key_size);
            if(cell) {return *cell;}
            else {throw_error("Key of size ",key_size," not found"); return get(0);}
        }

        void removeAtByIndex(uint32_t from_index, uint32_t to_index) {
            if(from_index>=to_index||size==0) return;
            uint32_t count = to_index-from_index;
            for(uint32_t i=0;i<capacity;) {
                CCol& c = get(i);
                if(c.storage&&c.index>=from_index&&c.index<to_index) {removeAt(i);}
                else {i++;}
            }
            for(uint32_t i=0;i<capacity;i++) {
                CCol& c = get(i);
                if(c.storage&&c.index>=to_index) {c.index-=count;}
            }
        }

        void removeAtByValue(uint32_t target_index) {
            uint32_t pos = 0;
            bool found = false;
            for(uint32_t i=0;i<capacity;i++) {
                CCol& c = get(i);
                if(c.storage) {
                    if(c.index==target_index) {found = true; pos = i;}
                    else if(c.index>target_index) {c.index-=1;}
                }
            }
            if(!found) {return;} //Nothing corresponding to the index was found so return early
            uint32_t traversed = 0;
            // get(pos).~CCol();   
            get(pos) = CCol{};
            size--;
            while(traversed<capacity) {
                uint32_t next_pos = (pos+1)%capacity;
                CCol& next = get(next_pos);
                if(!next.storage||cell_distance_from_home(next.hash, next_pos)==0) {return;}
                // memcpy(&storage[pos*sizeof(CCol)],(void*)&next,sizeof(CCol));
                // memset(&storage[next_pos*sizeof(CCol)],0,sizeof(CCol));
                get(pos) = std::move(next);
                next = CCol{};

                traversed++;
                pos = next_pos;
            }
        }
        void removeAtByIndex(uint32_t index) {
            removeAtByValue(index);
        }

        void removeAt(uint32_t pos) {
            uint32_t traversed = 0;
            // get(pos).~CCol();       
            get(pos) = CCol{};
            size--;     
            while(traversed<capacity) {
                uint32_t next_pos = (pos+1)%capacity;
                CCol& next = get(next_pos);
                if(!next.storage||cell_distance_from_home(next.hash, next_pos)==0) {return;}
                // memcpy(&storage[pos*sizeof(CCol)],(void*)&next,sizeof(CCol));
                // memset(&storage[next_pos*sizeof(CCol)],0,sizeof(CCol));
                get(pos) = std::move(next);
                next = CCol{};
                
                traversed++;
                pos = next_pos;
            }
            throw_error("QCellCol corrupted: removeAt traversed the entirety of capacity, meaning either capacity was corrupted or all cells were somehow set");
        }

        void shift_indices_forward(uint32_t index) {
            for(uint32_t i = 0;i<capacity;i++) {
                CCol& c = get(i);
                if(c.storage && c.index >= index) {
                    c.index++;
                }
            }
        }
        void shift_indices_backward(uint32_t index) {
            for(uint32_t i = 0; i<capacity;i++) {
                CCol& c = get(i);
                if(c.storage && c.index>index) {
                    c.index--;
                }
            }
        }

        list<CCol*> cells() {
            list<CCol*> to_return;
            for(uint32_t i=0;i<capacity;i++) {
                CCol& cell = get(i);
                if(cell.storage) {
                    to_return.push(&cell);
                }
            }
            std::sort(to_return.begin(), to_return.end(), [](CCol* a, CCol* b) {
                return a->index < b->index;
            });
            return to_return;
        }

        uint32_t first_tag() {
            for(uint32_t i=0;i<capacity;i++) {
                CCol& cell = get(i);
                if(cell.storage) {
                    return cell.tag;
                }
            }
            return 0;
        }
    };



    struct Col : TCol {
        Col() {}
        Col(uint32_t _size) :  TCol(_size) {}
        Col(uint32_t _size, uint32_t _tag) :  TCol(_size,_tag) {}
        Col(const Col& o) : TCol((const TCol&)o), heterogenous(o.heterogenous), label(o.label), cells(o.cells), free(o.free) {
            live.store(o.live.load(std::memory_order_relaxed), std::memory_order_relaxed);
            if(o.specialization == Spec::COL && o.storage && o.element_size > 0) {
                for(uint32_t i = 0; i < o.length(); i++) {
                    Col* dst = (Col*)sget(i);
                    Col* src = (Col*)o.sget(i);
                    memset(dst, 0, sizeof(Col));
                    new (dst) Col(*src);
                }
            }
        }
        Col(TCol q) : TCol(q) {}
        Col(Col&& o) noexcept : TCol(std::move(o)), heterogenous(o.heterogenous),label(std::move(o.label)), cells(std::move(o.cells)), free(std::move(o.free)) {
            live.store(o.live.load(std::memory_order_relaxed), std::memory_order_relaxed);
        }
        Col& operator=(Col&& o) {
            if(this == &o) return *this;
            TCol::operator=(std::move(o)); 
            heterogenous = o.heterogenous;
            live.store(o.live.load(std::memory_order_relaxed), std::memory_order_relaxed);
            label = std::move(o.label);
            cells = std::move(o.cells);
            free = std::move(o.free);
            return *this;
        }
        Col& operator=(const Col& o) {
            if(this == &o) return *this;
            Col tmp(o);
            return *this = std::move(tmp);
        }
        ~Col() {
            if(!storage || element_size == 0) return;
            switch(specialization) {
                case Spec::COL: {
                    for(uint32_t i = 0; i < length(); i++) {
                        ((Col*)sget(i))->~Col();
                    }
                } break;
                case Spec::PTR_COL: {
                    for(uint32_t i = 0; i < length(); i++) {
                        Col* ptr = *(Col**)sget(i);
                        if(ptr) { ptr->~Col(); delete ptr; }
                    }
                } break;
                default: break;
            }
        }
        bool heterogenous = false;
        QString label;
        QCellCol cells;
        list<uint32_t> free;
        std::atomic<uint8_t> live = true;

        void copy_metadata(Col& o) {
            element_size = o.element_size;
            tag = o.tag;
            specialization = o.specialization;
            form = o.form;
            cachelevel = o.cachelevel;
            heterogenous = o.heterogenous;
        }

        void erase() {
            label.clear();
            cells.clear();
            free.clear();
            QCol::clear();
        }
        
        inline void* get(uint32_t index) {
            if(heterogenous) {
                return qget(index);
            } else {
                return sget(index);
            }
        }
        inline void* operator[](uint32_t index) {return get(index);}
        inline void* last() {return qget(size-(element_size));}

        CCol makecell(uint32_t idx, const void* key, uint32_t key_size, uint32_t key_tag) {
            CCol c;
            c.store(key,key_size,key_tag);
            c.index = idx;
            return c;
        }
        CCol makecell(uint32_t idx, uint32_t h) {
            CCol c;
            uint8_t dummy = 1;
            c.store(&dummy, 1);
            c.index = idx;
            c.hash = h;
            return c;
        }

        void qput(const void* element, const void* key, uint32_t key_size, uint32_t key_tag) {
            CCol c = makecell(length(),key,key_size,key_tag);
            push(element);
            cells.scan_for_slot(std::move(c));
        }

        void addcell(uint32_t idx, const void* key, uint32_t key_size, uint32_t key_tag) {
            CCol c = makecell(idx,key,key_size,key_tag);
            cells.scan_for_slot(std::move(c));
        }

        inline CCol& getOrPut(const void* key, uint32_t key_size, uint32_t key_tag) {
            CCol* cell = cells.find_cell(key, key_size);
            if(cell) {return *cell;}
            else {
                CCol c;
                c.store(key,key_size,key_tag);
                c.index = length();
                cells.scan_for_slot(std::move(c));
                push_default();
                return cells.get(key,key_size);
            }
        }
        inline void* getOrPutData(const void* key, uint32_t key_size, uint32_t key_tag = 0) {
            CCol* cell = cells.find_cell(key, key_size);
            if(cell) {return sget(cell->index);}
            else {
                CCol c;
                c.store(key,key_size,key_tag);
                uint32_t idx = length();
                c.index = idx;
                cells.scan_for_slot(std::move(c));
                push_default();
                return sget(idx);
            }
        }

        uint32_t getidx(const void* key, uint32_t key_size) {
            CCol* c = cells.find_cell(key,key_size);
            if(c) {return c->index;} 
            else {
                throw_error("Col:getidx Key not found of size ",key_size);
                return 0;
            }
        }

        void* get(const void* key, uint32_t key_size) {
            uint32_t idx = getidx(key,key_size);
            if(ERROR_FLAG) {return nullptr;}
            else return get(idx);
        }
        inline bool hasKey(const void* key, uint32_t key_size) {return cells.hasKey(key,key_size);}
        
        inline bool hasKeyByHash(uint32_t h) {return cells.getCellByHash(h)!=nullptr;}
        uint32_t getidxByHash(uint32_t h) {
            CCol* c = cells.getCellByHash(h);
            if(c) {return c->index;} 
            else {
                throw_error("Col:getidxByHash Hash not found: ",h);
                return 0;
            }
        }
        inline void* getByHash(uint32_t h) {
            uint32_t idx = getidxByHash(h);
            if(ERROR_FLAG) {return nullptr;}
            else return get(idx);
        }

        void put(const std::string& str, const void* element, uint32_t tag = 0) {if(tag==0) {tag=string_id;} qput(element,str.data(),str.length(),tag);}
        void* get(const std::string& str) {return get(str.data(), str.length());}
        bool hasKey(const std::string& str) {return hasKey(str.data(), str.length());}
        void put(uint64_t u64, const void* element, uint32_t tag = 0) {qput(element,(void*)&u64,8,tag);}
        void* get(uint64_t u64) {return get((void*)&u64, 8);}
        bool hasKey(uint64_t u64) {return hasKey((void*)&u64, 8);}
        bool hasKey(uint32_t u32) {return hasKey((void*)&u32, 4);}
        void put(Ptr p, const void* element, uint32_t tag = 0) {if(tag==0) {tag=ptr_id;} qput(element, (void*)&p, sizeof(Ptr), tag);}
        void* get(Ptr p) {return get((void*)&p, sizeof(Ptr));}
        bool hasKey(Ptr p) {return hasKey((void*)&p, sizeof(Ptr));}

        void insert_default(uint32_t index) {
            TCol::insert_default(index);
            CHECK_ERROR("Col::insert_default failed");
            if(!cells.empty()) {
                cells.shift_indices_forward(index);
            }
        }
        void insert(uint32_t index, const void* element) {
            TCol::insert(index, element);
            CHECK_ERROR("Col::insert failed");
            if(!cells.empty()) {
                cells.shift_indices_forward(index);
            }
        }

        void removeAt(uint32_t index) {
            if(!cells.empty()) {cells.removeAtByValue(index);}
            TCol::removeAt(index);
        }
        void pop(void* out) {
            if(!cells.empty()) {cells.removeAtByValue(length()-1);}
            TCol::pop(out);
        }
        void* take(uint32_t index) {
            if(!cells.empty()) {cells.removeAtByValue(index);}
            return TCol::take(index)[0]; //<- CHECK THIS LATER!!! THIS WAS JUST A COPY PASTE
        }
        QCol take_range(uint32_t from, uint32_t to) {
            DEBUG_ONLY(
                if(from>to||to>length()) {
                    throw_error("Invalid range in Col::take_range");
                    return QCol();
                }
            )
            if(from==to) return QCol();
            if(!cells.empty()) {cells.removeAtByIndex(from,to);}
            return TCol::take_range(from,to);
        }

        inline list<CCol*> allCells() {
            return cells.cells();
        }
        uint32_t cell_tag() {
            if(cells.empty()) {return 0;}
            return cells.first_tag();
        }

        bool try_lock(double wait_for = 0.0) {
            bool has_acquired_lock = false;
            if(wait_for>0.0) {
                Log::Line l; l.start();
                while(l.time_s()<wait_for) {
                    if(!has_acquired_lock) {
                        uint8_t cur = live.load();
                        if(cur >= 128) return false;
                        if(live.compare_exchange_weak(cur, cur | 128)) {has_acquired_lock = true;};
                    } else if(live.load()==128) {
                        return true;
                    }
                }
                return false;
            } else if(wait_for==0.0) {
                uint8_t expected = 0;
                return live.compare_exchange_strong(expected, 128);
            } else {
                while(true) {
                    if(!has_acquired_lock) {
                        uint8_t cur = live.load();
                        if(cur >= 128) {
                            continue; //Wait for other writters to finish
                        }
                        if(live.compare_exchange_weak(cur, cur | 128)) {has_acquired_lock = true;};
                    } else if(live.load()==128) {
                        return true;
                    }
                }
                return false;
            }
        }
        bool try_lock_forever() {return try_lock(-1.0);}
        bool try_lock_for(double wait_for) {return try_lock(wait_for);}
        void unlock() {
            uint8_t cur = live.load();
            if(cur == 128) {
                live.store(0);
            } else {
                live.fetch_sub(1);
            }
        }

        bool try_read(double wait_for = 0.0) {
            if(wait_for > 0.0) {
                Log::Line l; l.start();
                while(l.time_s() < wait_for) {
                    uint8_t cur = live.load();
                    if(cur>=127) continue; //Techincally the check is >=128, but we use 127 because that's also the saturated mark (we have only 7 bits)
                    if(live.compare_exchange_weak(cur, cur + 1)) return true;
                }
                return false;
            } else if(wait_for == 0.0) {
                uint8_t cur = live.load();
                if(cur>=127) return false;
                return live.compare_exchange_strong(cur, cur + 1);
            } else {
                while(true) {
                    uint8_t cur = live.load();
                    if(cur<127) {
                        if(live.compare_exchange_weak(cur, cur + 1)) return true;
                    }
                }
            }
        }
        bool try_read_forever() {return try_read(-1.0);}
        bool try_read_for(double wait_for) {return try_read(wait_for);}

        inline Col& add();
        uint32_t add_idx() {
            Col& col = add();
            CHECK_ERROR_VAL(0,"Error while adding, no index can be returned");
            return indexof(&col);
        }
        Col& add(uint32_t esize, uint32_t tag) {
            Col& c = add();
            c.element_size = esize; c.tag = tag;
            return c;
        }
        Col& add(const std::string& label, uint32_t esize, uint32_t tag) {
            Col& c = add(esize,tag);
            c.label = label;
            return c;
        }
        uint32_t add_idx(const std::string& label, uint32_t esize, uint32_t tag) {
            Col& c = add(label,esize,tag);
            return indexof(&c);
        }
    };

    inline uint32_t note_value(Col& col, const std::string& label, uint32_t esize, uint32_t tag) {return col.add_idx(label,esize,tag);}

    static inline Col col1_ref;

    Col& Col::add() {
        if(specialization==Spec::COL) {
            if(element_size!=sizeof(Col)) {
                throw_error("Col::add this col is not sized to store other cols");
                return col1_ref;
            }
            push_default();
            void* place = last();
            Col* col = new (place) Col();
            return *col;
        } else if(specialization==Spec::PTR_COL) {
            if(element_size!=sizeof(void*)) {
                throw_error("Col::add this col is not sized to store pointers");
                return col1_ref;
            }
            Col* col = new Col();
            push(col);
            return *col;
        } else {
            throw_error("Col::add this col is not specialized to store other cols");
            return col1_ref;
        }
    }

    //Convience for ergonomic white/blacklist things
    struct _lookup {
        _lookup(list<std::string> init, bool _default_state) 
        : default_state(_default_state)  {
            for(auto s : init) {
                lookup[s] = !default_state;
            }
        }

        map<std::string,bool> lookup;
        bool default_state;

        bool operator[](const std::string& key) {
            return lookup.getOrDefault(key,default_state);
        }
    };

    struct ColCol : Col {
        ColCol() {specialization = Spec::COL;  element_size = sizeof(Col);}
        Col& get(uint32_t idx) {return *(Col*)Col::get(idx);}
        Col& get(const std::string& s) {return *(Col*)Col::get(s);}
        inline Col& operator[](uint32_t index) {return get(index);}
    };

    struct ColColCol : Col {
        ColColCol() {specialization = Spec::COL; element_size = sizeof(ColCol);}
        ColCol& get(uint32_t idx) {return *(ColCol*)Col::get(idx);}
        ColCol& get(const std::string& s) {return *(ColCol*)Col::get(s);}
        inline ColCol& operator[](uint32_t index) {return get(index);}
        ColCol& add() {Col& c = Col::add(); c.specialization = Spec::COL; c.element_size = sizeof(Col); return (ColCol&)c;}
        uint32_t add_idx() {
            ColCol& col = add();
            CHECK_ERROR_VAL(0,"Error while adding, no index can be returned");
            return indexof(&col);
        }
    };

    struct PtrColColCol : Col {
        PtrColColCol() {specialization = Spec::PTR_COL; element_size = sizeof(void*);}
        ColColCol& get(uint32_t idx) {return **(ColColCol**)Col::sget(idx);}
        inline ColColCol& operator[](uint32_t index) {return get(index);}
        ColColCol* add() {
            ColColCol* c = new ColColCol();
            push((void*)&c);
            c->specialization = Spec::COL; c->element_size = sizeof(Col); 
            return c;
        }
        uint32_t add_idx() {
            ColColCol* col = add();
            CHECK_ERROR_VAL(0,"Error while adding, no index can be returned");
            return length()-1; //<- indexof is the more general case, but can't be used in the Ptr case.
        }
        // ColColCol* create(const std::string& label) {
        //     ColColCol* c = add();
        //     c->label = label;
        //     c->addcell(label.data(),
        //     return col;
        // }
    };

    struct PtrPtrColColCol : Col {
        PtrPtrColColCol() {specialization = Spec::PTR_COL; element_size = sizeof(void*);}
        PtrColColCol& get(uint32_t idx) {return **(PtrColColCol**)Col::sget(idx);}
        inline PtrColColCol& operator[](uint32_t index) {return get(index);}
        PtrColColCol* add() {
            PtrColColCol* c = new PtrColColCol();
            push((void*)&c);
            c->specialization = Spec::COL; c->element_size = sizeof(Col); 
            return c;
        }
        uint32_t add_idx() {
            PtrColColCol* col = add();
            CHECK_ERROR_VAL(0,"Error while adding, no index can be returned");
            return length()-1; //<- indexof is the more general case, but can't be used in the Ptr case.
        }
    };

    inline static void write_qcol(std::ostream& out, QCol& col, bool include_data) {
        write_raw<uint32_t>(out, col.size);
        if(include_data) {
            out.write((const char*)col.storage, col.size);
        }
    }
    inline static void read_qcol(std::istream& in, QCol& col, bool include_data) {
        uint32_t size = read_raw<uint32_t>(in);
        col.resize(size);
        if(include_data) {
            in.read((char*)col.storage, col.size);
        }
    }

    inline static void write_ccol(std::ostream& out, CCol& col) {
        write_raw<uint32_t>(out, col.tag);
        write_raw<uint32_t>(out, col.hash);
        write_raw<uint32_t>(out, col.index);
        write_raw<uint32_t>(out, col.size);
        out.write((const char*)col.storage, col.size);
    }
    inline static CCol read_ccol(std::istream& in) {
        CCol col;
        col.tag = read_raw<uint32_t>(in);
        col.hash = read_raw<uint32_t>(in);
        col.index = read_raw<uint32_t>(in);
        uint32_t size = read_raw<uint32_t>(in);
        col.resize(size);
        in.read((char*)col.storage, col.size);
        return col;
    }

    inline static void write_qcellcol(std::ostream& out, QCellCol& cells) {
        uint32_t count = 0;
        list<CCol*> to_save;
        for(uint32_t i = 0; i < cells.length(); i++) {
            if(cells.get(i).storage) {
                count++;
                to_save << &cells.get(i);
            }
        }
        write_raw<uint32_t>(out, count);
        for(uint32_t i = 0; i < to_save.length(); i++) {
            CCol& c = *to_save[i];
            write_ccol(out, *to_save[i]);
        }
    }
    inline static void read_qcellcol(std::istream& in, QCellCol& cells) {
        uint32_t count = read_raw<uint32_t>(in);
        for(uint32_t i = 0; i < count; i++) {
            CCol c = read_ccol(in);
            c.hash = hashBytes(c.storage,c.size);
            cells.scan_for_slot(std::move(c));
        }
    }

    inline static void write_tcol(std::ostream& out, TCol& col) {
        write_raw<uint32_t>(out, col.element_size);
        write_raw<uint32_t>(out, col.tag);
        write_raw<uint32_t>(out, col.hash);
        write_raw<uint32_t>(out, col.index);
        write_raw<uint16_t>(out, col.gen);
        write_raw<uint8_t>(out, (uint8_t)col.specialization);
        bool should_include_data = true;
        if(col.specialization==Spec::COL||col.specialization==Spec::PTR_COL) {should_include_data = false;}
        write_qcol(out,col,should_include_data);
    }
    inline static void read_tcol(std::istream& in, TCol& col) {
        col.element_size = read_raw<uint32_t>(in);
        col.tag = read_raw<uint32_t>(in);
        col.hash = read_raw<uint32_t>(in);
        col.index = read_raw<uint32_t>(in);
        col.gen = read_raw<uint16_t>(in);
        col.specialization = (Spec)read_raw<uint8_t>(in);
        bool should_include_data = true;
        if(col.specialization==Spec::COL||col.specialization==Spec::PTR_COL) {should_include_data = false;}
        read_qcol(in,col,should_include_data);
    }

    inline static void write_col(std::ostream& out, Col& col) {
        write_raw<bool>(out, col.heterogenous);
        write_qcellcol(out, col.cells);
        write_qcol(out, col.label, true);
        write_raw<uint32_t>(out, col.free.length());
        for(uint32_t i = 0; i < col.free.length(); i++) {
            write_raw<uint32_t>(out, col.free[i]);
        }
        write_tcol(out,col);
        if(col.specialization==Spec::COL) {
            for(uint32_t i=0;i<col.length();i++) {
                write_col(out,*(Col*)col[i]);
            }
        }
    }
    inline static void read_col(std::istream& in, Col& col) {
        col.heterogenous = read_raw<bool>(in);
        read_qcellcol(in,col.cells);
        read_qcol(in,col.label,true);
        uint32_t freelen = read_raw<uint32_t>(in);
        for(uint32_t i=0; i<freelen; i++) {
            col.free << read_raw<uint32_t>(in);
        }
        read_tcol(in,col);
        if(col.specialization==Spec::COL) {
            uint32_t datalen = col.length();
            col.size = 0;
            for(uint32_t i=0;i<datalen;i++) {
                read_col(in,col.add());
            }
        }
    }

    // inline void save_test() {
    //     print("SAVE TEST");
    //     ColColCol unit;
    //     ColCol& pool = unit[unit.add_idx()];
    //     print("POOL 1");
    //     Col& col = pool.add();
    //     col.element_size = 4;
    //     int a = 6; int b = 9; int c = 12;
    //     col.push((void*)&a);  col.put("test_a",(void*)&b);  col.put("test_b",(void*)&c);
    //     col.label = "col1";

    //     print("POOL 2");
    //     ColCol& pool_2 = unit[unit.add_idx()];
    //     Col& col_2 = pool_2.add();
    //     col_2.element_size = 4;
    //     col_2.push((void*)&c); col_2.put("test_a",(void*)&a);  col_2.put("test_b",(void*)&b);
    //     col_2.label = "col2";

    //     print(*(int*)unit[0][0][0]," : ",*(int*)unit[1][0][0]," : ",*(int*)unit[0][0][2]," : ",*(int*)unit[1][0][2]);
    //     print(*(int*)unit[0][0].get("test_a")," : ",*(int*)unit[1][0].get("test_a"));

    //     auto out = openWriteStream("savetest.gsu");
    //     print("SAVING");
    //     write_col(out,unit);
    //     out.close();
    // }


    inline void test_acorn() {
        



        // save_test();
        // ColColCol unit;
        // auto in = openReadStream("savetest.gsu");
        // print("LOADING");
        // read_col(in,unit);
        // print("LOADED");
        // in.close();

        // print(*(int*)unit[0][0][0]," : ",*(int*)unit[1][0][0]," : ",*(int*)unit[0][0][2]," : ",*(int*)unit[1][0][2]);
        // print(*(int*)unit[0][0].get("test_a")," : ",*(int*)unit[1][0].get("test_a"));
        // print(unit[1][0].label);
    }



    //Convinces for the C++ layer
    template<typename K, typename V>
    struct MapCol : Col {
        static_assert(std::is_trivially_copyable_v<K> && std::is_trivially_copyable_v<V>);
        MapCol() = delete;
        MapCol(const MapCol&) = delete;
        MapCol(MapCol&&) = delete;
        MapCol& operator=(const MapCol&) = delete;
        MapCol& operator=(MapCol&&) = delete;
        V* find(K key) {
            CCol* cell = cells.find_cell(&key, sizeof(K));
            if(cell) {
                return (V*)sget(cell->index);
            } else {
                return nullptr;
            }
        }
        V& at(K key) {
            V* v = find(key);
            if(!v) {throw std::out_of_range("MapCol::at key not found");}
            return *v;
        }
        V& operator[](K key) {return *(V*)getOrPutData(&key, sizeof(K));}
        bool has(K key) {return find(key) != nullptr;}
        V getOrDefault(K key, V def) {V* v = find(key); if(v) {return *v;} else {return def;}}
    };
    static_assert(sizeof(MapCol<uint32_t,int>) == sizeof(Col));

    template<typename T>
    static T& interpret_col_as(Col& c) {
        return (T&)c;
    }
}

