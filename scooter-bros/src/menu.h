#pragma once
uint32_t replaceApp=0,conditionSales=0,standardRegistration=0;
// Only set after both sale watches have been installed on the script thread.
bool salesLive=false;
bool salesEnabled(){
    return salesLive&&!session::stale()&&api->config.get_bool(api->config.ctx,enabled);
}
bool useApp(){
    return replaceApp&&api->config.get_bool(api->config.ctx,replaceApp);
}
bool registerControls(){
    auto& c=api->config;
    if(!c.register_button)return false;
    auto label=[](const char* t){return pengvin_utf8_t{reinterpret_cast<const uint8_t*>(t),std::strlen(t)};};
    replaceApp=c.register_bool(c.ctx,label("replace_app"),label("Scooter Bros replacement"),
        label("Use the new service page and preserve damage on Joey calls. Switch off for original deliveries and Premium."),true,nullptr,0);
    physical=c.register_bool(c.ctx,label("shop_repairs"),label("Shop repairs"),
        label("Fuel only at stations. At a garage, use A, Cross or Enter to review, then press again to pay. Back cancels."),true,nullptr,0);
    standardRegistration=c.register_bool(c.ctx,label("standard_registration"),label("Standard registration fees"),
        label("Charge the standard model fee for supported discounted finds. Leave scripted free registrations alone."),true,nullptr,0);
    conditionSales=c.register_bool(c.ctx,label("condition_sales"),label("Damage-based sales"),
        label("Shop menus only. Dialogue sales use game prices. Deduct repairs or pay $250 for a wreck."),false,nullptr,0);
    recording=c.register_bool(c.ctx,label("service_trace"),label("Service log"),
        label("Observe Scooter Bros menu choices, service fees and balance changes on requests."),true,nullptr,0);
    notices=c.register_bool(c.ctx,label("estimates"),label("Damage estimates"),
        label("Show estimates on a change of damage tier while driving."),false,nullptr,0);
    return physical&&standardRegistration&&conditionSales&&replaceApp&&recording&&notices&&c.register_button(c.ctx,label("estimate"),label("Estimate current repair"),
        label("Compare garage and Scooter Bros repairs before delivery."),press,Estimate);
}
