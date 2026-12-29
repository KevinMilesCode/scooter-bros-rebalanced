    {
        using namespace registration;
        auto w=find(0xa3c0b63c);
        auto t=find(0x6229af54);
        assert(w&&w->kit==0x69a659de&&w->base==0x5bab7d3f);
        assert(t&&t->base==0x383e3797);
        assert(!find(0)&&!find(w->base)&&!find(w->kit)&&!find(0x7a0c9e46));
        for(auto& e:editions)assert(find(e.item)==&e);
        const Price offer{w,9500,31650};
        assert(offer&&!(Price{w,0,31650})&&!(Price{w,9500,0})&&!(Price{w,31650,9500}));
        uintptr_t addr=arena+0x100,parts=arena+0x180;
        Cost row{stockdb::buy,1,stockdb::type,0,parts,0};
        Array a{base+0xabc4750,1,1,8,0,0x41,arena+0xa00};
        put(0xa10,0xa931dda3c66227dcULL);
        stockdb::Part price{stockdb::dollar,9500};
        auto read=[](uintptr_t p,void* dataOut,size_t len){
            if(p<arena||len>bytes||p-arena>bytes-len)return false;
            std::memcpy(dataOut,data+(p-arena),len);return true;
        };
        auto target=[&]{
            put(0x100,row);put(0x180,a);put(0x1a8,price);
            return amount(base,addr,offer,read);
        };
        assert(target()==parts+44);
        a.element+=0x100;assert(!target());put(0xb10,0xa931dda3c66227dcULL);assert(target()==parts+44);
        price.currency=1;assert(!target());price.currency=stockdb::dollar;
        price.amount=0;assert(!target());price.amount=9500;
        a.count=2;assert(!target());a.count=1;
        a.stride=4;assert(!target());a.stride=8;
        row.kind=0x82f1e033;assert(!target());row.kind=stockdb::buy;
        row.parts=UINTPTR_MAX-7;assert(!target());
        Order request{};
        request.type=arena+0x900;put(0x910,0xf6d4fcb9b1a6f05fULL);request.kind=0x05a6c39d;
        request.base=w->base;request.units=1;request.charge=included;request.attachments=arena+0x400;
        Array items{base+0xabc4750,2,2,8,1,10,0x1891d3b50ULL};
        Attachment trim{},edition{};
        trim.type=edition.type=items.element;trim.units=edition.units=1;
        trim.sku=123;trim.charge=included;
        edition.sku=w->item;edition.slot=0x655ed677;edition.charge=stockdb::buy;
        auto match=[&](){
            put(0x300,request);put(0x400,items);
            put(0x428,arena+0x500);put(0x430,arena+0x600);
            put(0x500,trim);put(0x600,edition);
            return paidRow(base,arena+0x300,offer,read);
        };
        assert(match()==arena+0x600);
        put(0x910,0ULL);assert(!match());put(0x910,0xf6d4fcb9b1a6f05fULL);
        edition.charge=included;assert(!match()); // Free mission grant.
        edition.charge=stockdb::buy;
        trim.charge=stockdb::buy;assert(!match()); // Two paid rows.
        trim.charge=included;trim.sku=w->item;assert(!match());trim.sku=123;
        request.base=t->base;assert(!match());request.base=w->base;
        edition.sku=t->item;assert(!match());edition.sku=w->item;
        request.charge=stockdb::registration;assert(!match());request.charge=included;
        items.count=items.capacity=97;assert(!match());
        puts("PASS  paid attachment only, scripted grants, model mismatch, duplicate and mixed carts left alone");
        std::memset(data,0,sizeof data);
        puts("PASS  edition IDs, untouched standard model, single dollar component and price bounds");
    }
