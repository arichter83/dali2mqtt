#include "dali/InputEventDecoder.hxx"
#include <cassert>
#include <cstring>
#include <iostream>

using daliMQTT::decodeInputEvent;
using daliMQTT::packSniffedBits;

int main() {
    struct Frame { uint32_t raw; uint8_t address; uint8_t instance; uint16_t info; };
    const Frame observed[] = {
        {0x04840C,2,1,12}, {0x048C02,2,3,2}, {0x068002,3,0,2},
        {0x068402,3,1,2}, {0x068802,3,2,2}, {0x068C02,3,3,2},
        {0x068809,3,2,9}, {0x06880C,3,2,12}
    };
    for (const auto& test : observed) {
        const auto e = decodeInputEvent(test.raw);
        assert(e && std::strcmp(e->address_type,"short")==0);
        assert(std::strcmp(e->scheme,"device_instance")==0);
        assert(e->address == test.address && e->instance_number == test.instance);
        assert(!e->instance_type && e->event_info == test.info);
    }
    // Address 63 / instance 31 / all ten event bits set.
    const auto edge = decodeInputEvent(0x7EFFFF);
    assert(edge && edge->address == 63 && edge->instance_number == 31 && edge->event_info == 1023);
    const auto device = decodeInputEvent((7u<<17)|(1u<<10)|0x301u);
    assert(device && std::strcmp(device->scheme,"device")==0 && device->address==7);
    assert(device->instance_type==1 && !device->instance_number && device->event_info==769);
    const auto group = decodeInputEvent(0x800000u|(29u<<17)|(3u<<10)|0x103u);
    assert(group && std::strcmp(group->scheme,"device_group")==0 && group->address==29);
    assert(group->instance_type==3 && !group->instance_number && group->event_info==259);
    const auto instance = decodeInputEvent(0x808000u|(1u<<17)|(5u<<10)|0x202u);
    assert(instance && std::strcmp(instance->scheme,"instance")==0 && instance->address==1);
    assert(instance->instance_type==1 && instance->instance_number==5 && instance->event_info==514);
    const auto ig = decodeInputEvent(0xC00000u|(31u<<17)|(4u<<10)|0x3ffu);
    assert(ig && std::strcmp(ig->scheme,"instance_group")==0 && ig->address==31);
    assert(ig->instance_type==4 && !ig->instance_number && ig->event_info==1023);
    assert(!decodeInputEvent(0x05FE30)); // 24-bit QueryDeviceStatus
    assert(!decodeInputEvent(0x078802)); // command, not event
    assert(!decodeInputEvent(0xC08000)); // not an instance event (reserved/power cycle)
    assert(!decodeInputEvent(0x1000000));
    const uint8_t normal[]={0x06,0x88,0x02,0};
    const uint8_t partial[]={0x06,0x88,0x01,0};
    const uint8_t max[]={0xff,0xff,0xff,0xff};
    assert(packSniffedBits(normal,24)==0x068802);
    assert(packSniffedBits(partial,23)==0x034401);
    assert(packSniffedBits(max,32)==0xffffffff);
    assert(packSniffedBits(max,33)==0);
    std::cout << "PASS: eight captured telegrams, five schemes, 10-bit boundary, command rejection, 23-bit diagnostic packing\n";
}
