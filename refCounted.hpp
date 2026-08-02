#include <cinttypes>
#include <concepts>
#include <utility>
#include "concepts.hpp"
#include "type.hpp"
namespace soup
{   
    template<typename DATA_T, std::integral COUNTER_T = uint32_t>
    struct RefCounted
    {
        struct RefCountedData;
    protected:
        RefCountedData *data;
    public:
        inline RefCounted();
        template<typename... ARGS_TP>
        requires constructor_argument_match_c<DATA_T, ARGS_TP...>
        inline RefCounted(ARGS_TP&&... ctorArgs);
        inline RefCounted(const RefCounted& other);
        inline RefCounted(RefCounted&& other);

        inline ~RefCounted();

        DATA_T* Get() {return data;}
        const DATA_T* Get() const {return data;}

        inline RefCounted& operator=(const RefCounted& other);
        inline RefCounted& operator=(RefCounted&& other);
        inline DATA_T& operator*();
        inline const DATA_T& operator*() const;
        inline DATA_T* operator->();
        inline const DATA_T* operator->() const;

    };

    template<typename DATA_T, std::integral COUNTER_T>
    struct RefCounted<DATA_T, COUNTER_T>::RefCountedData final
    {
    public:
        mutable COUNTER_T refCount = 0;
        DATA_T data;

        template<typename... ARGS_TP>
        requires constructor_argument_match_c<DATA_T, ARGS_TP...>
        inline RefCountedData(ARGS_TP&&... contructorArgs);
        inline const RefCountedData* Acquire() const;
        // returns this if object persists, else, returns nullptr
        inline const RefCountedData* Release() const;
    };

    template<typename DATA_T, std::integral COUNTER_T>
    inline RefCounted<DATA_T, COUNTER_T>::RefCounted() :
        data(new RefCountedData())
    {
        
    }
    template<typename DATA_T, std::integral COUNTER_T>
    template<typename... ARGS_TP>
    requires constructor_argument_match_c<DATA_T, ARGS_TP...>
    inline RefCounted<DATA_T, COUNTER_T>::RefCounted(ARGS_TP&&... ctorArgs) :
        data(new RefCountedData(std::forward<ARGS_TP>(ctorArgs)... ))
    {
        
    }
    
    template<typename DATA_T, std::integral COUNTER_T>
    inline RefCounted<DATA_T, COUNTER_T>::RefCounted(const RefCounted& other) :
        data(other.data->Acquire())
    {

    }
    template<typename DATA_T, std::integral COUNTER_T>
    inline RefCounted<DATA_T, COUNTER_T>::RefCounted(RefCounted&& other) :
        data(other.data)
    {
        other.data = nullptr;
    }

    template<typename DATA_T, std::integral COUNTER_T>
    inline RefCounted<DATA_T, COUNTER_T>::~RefCounted()
    {
        static_assert(sizeof(RefCounted) == sizeof(void*));
        if(data) data->Release();
    }

    // OPERATORS

    template<typename DATA_T, std::integral COUNTER_T>
    inline RefCounted<DATA_T, COUNTER_T>& RefCounted<DATA_T, COUNTER_T>::operator=(const RefCounted& other)
    {
        if(this == &other)
            return *this;
        if(data)
            data->Release();
        other.data->Acquire();
        data = other.data;
        return *this;
    }

    template<typename DATA_T, std::integral COUNTER_T>
    inline RefCounted<DATA_T, COUNTER_T>& RefCounted<DATA_T, COUNTER_T>::operator=(RefCounted&& other)
    {
        if(&other == this) return *this;
        if(data)
            data->Release();
        data = other.data;
        other.data = nullptr;
        return this;
    }

    template<typename DATA_T, std::integral COUNTER_T>
    inline DATA_T& RefCounted<DATA_T, COUNTER_T>::operator*()
    {
        return data->data;
    }

    template<typename DATA_T, std::integral COUNTER_T>
    inline const DATA_T& RefCounted<DATA_T, COUNTER_T>::operator*() const
    {
        return data->data;
    }

    template<typename DATA_T, std::integral COUNTER_T>
    inline DATA_T* RefCounted<DATA_T, COUNTER_T>::operator->()
    {
        return &data->data;
    }

    template<typename DATA_T, std::integral COUNTER_T>
    inline const DATA_T* RefCounted<DATA_T, COUNTER_T>::operator->() const
    {
        return &data->data;
    }

    template<typename DATA_T, std::integral COUNTER_T>
    template<typename... ARGS_TP>
    requires constructor_argument_match_c<DATA_T, ARGS_TP...>
    inline RefCounted<DATA_T, COUNTER_T>::RefCountedData::RefCountedData(ARGS_TP&&... contructorArgs) :
        data(forward<ARGS_TP>(contructorArgs)...),
        refCount(0)
    {
        ++refCount;
    }

    template<typename DATA_T, std::integral COUNTER_T>
    inline const RefCounted<DATA_T, COUNTER_T>::RefCountedData* RefCounted<DATA_T, COUNTER_T>::RefCountedData::Acquire() const
    {
        ++refCount;
        return this;
    }

    // returns this if object persists, else, returns nullptr
    template<typename DATA_T, std::integral COUNTER_T>
    inline const RefCounted<DATA_T, COUNTER_T>::RefCountedData* RefCounted<DATA_T, COUNTER_T>::RefCountedData::Release() const
    {
        if( --refCount == 0 )
        {
            delete this;
            return nullptr;
        }
        return this;
    }

}