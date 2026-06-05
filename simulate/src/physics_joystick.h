#pragma once

#include <iostream>
#include <cerrno>
#include <cstring>
#include <unitree/dds_wrapper/common/unitree_joystick.hpp>
#include "joystick/joystick.h"
#include <memory>


class XBoxJoystick : public unitree::common::UnitreeJoystick
{
public:
    XBoxJoystick(std::string device, int bits = 15)
	: unitree::common::UnitreeJoystick()
	{
		std::cout << "[JS] Opening device: " << device << std::endl;
		js_ = std::make_unique<Joystick>(device);
		if(!js_->isFound()) {
			std::cout << "Warning: Joystick open failed: " << strerror(errno) << " (errno=" << errno << "). Running without joystick." << std::endl;
		} else {
			std::cout << "[JS] Joystick opened successfully." << std::endl;
		}
        max_value_ = 1 << (bits - 1);

        // Disable smoothing for triggers - they need immediate response
        LT.smooth = 1.0;
        LT.threshold = 0.1;
        RT.smooth = 1.0;
        RT.threshold = 0.1;
	}

    void update() override
    {
        if (!js_ || !js_->isFound()) return;  // No joystick available
        js_->getState();

        // Calibrate baseline on first call
        // Note: On some Xbox controllers, LT=axis[5], RT=axis[2] (swapped)
        if (!calibrated_) {
            base_lt_ = js_->axis_[5];  // LT is axis 5
            base_rt_ = js_->axis_[2];  // RT is axis 2
            base_dx_ = js_->axis_[6];
            base_dy_ = js_->axis_[7];
            calibrated_ = true;
            std::cout << "[JS CALIB] base_lt=" << base_lt_ << " base_rt=" << base_rt_ << std::endl;
        }

        // DEBUG: Print ALL button and axis states to find correct mapping
        static int __js_dbg = 0;
        if ((++__js_dbg % 100) == 1) {
            std::cout << "[JS BTN] ";
            for (int i = 0; i < 12; ++i) {
                std::cout << i << ":" << js_->button_[i] << " ";
            }
            std::cout << std::endl;
            std::cout << "[JS AXIS] ";
            for (int i = 0; i < 8; ++i) {
                std::cout << i << ":" << js_->axis_[i] << " ";
            }
            std::cout << " base_lt=" << base_lt_ << " base_dy=" << base_dy_ << std::endl;
        }

        // Button mapping for Xbox Series controller (verified with jstest)
        // Xbox Wireless Controller via Bluetooth: different from USB/xpad mapping
        back(js_->button_[10]);  // View button
        start(js_->button_[11]); // Menu button
        LB(js_->button_[6]);     // Left bumper (BT: 6, not 4)
        RB(js_->button_[7]);     // Right bumper (BT: 7, not 5) - CONFIRMED
        A(js_->button_[0]);
        B(js_->button_[1]);
        X(js_->button_[3]);      // X face button (BT: 3) - CONFIRMED
        Y(js_->button_[4]);      // Y face button (BT: 4)

        // Xbox triggers rest at -32767 (not 0), so use fixed threshold at ~15% press.
        // axis[5]=LT, axis[4]=RT on this controller (not axis[2]).
        const int TRIG_REST  = -32767;
        const int TRIG_PRESS = -27000;  // ~15% of full travel above rest
        const int THR_DPAD   = 1;

        up((js_->axis_[7] - base_dy_) < -THR_DPAD);
        down((js_->axis_[7] - base_dy_) > THR_DPAD);
        left((js_->axis_[6] - base_dx_) < -THR_DPAD);
        right((js_->axis_[6] - base_dx_) > THR_DPAD);
        LT(js_->axis_[5] > TRIG_PRESS);  // LT: axis[5] goes -32767→+32767
        RT(js_->axis_[4] > TRIG_PRESS);  // RT: axis[4] goes -32767→+32767

        lx(double(js_->axis_[0]) / max_value_);
        ly(-double(js_->axis_[1]) / max_value_);
        rx(double(js_->axis_[3]) / max_value_);
        ry(-double(js_->axis_[4]) / max_value_);
    }
private:
	std::unique_ptr<Joystick> js_;
	int max_value_;
	bool calibrated_ = false;
	int base_lt_ = 0, base_rt_ = 0, base_dx_ = 0, base_dy_ = 0;
};


class SwitchJoystick : public unitree::common::UnitreeJoystick
{
public:
    SwitchJoystick(std::string device, int bits = 15)
	: unitree::common::UnitreeJoystick()
	{
		js_ = std::make_unique<Joystick>(device);
		if(!js_->isFound()) {
			std::cout << "Warning: Joystick open failed. Running without joystick." << std::endl;
			// Don't exit - allow running without joystick
		}
        max_value_ = 1 << (bits - 1);
	}

    void update() override
    {
        if (!js_ || !js_->isFound()) return;  // No joystick available
        js_->getState();
        back(js_->button_[10]);
        start(js_->button_[11]);
        LB(js_->button_[6]);
        RB(js_->button_[7]);
        A(js_->button_[0]);
        B(js_->button_[1]); 
        X(js_->button_[3]);
        Y(js_->button_[4]);
        up(js_->axis_[7] < 0);
        down(js_->axis_[7] > 0);
        left(js_->axis_[6] < 0);
        right(js_->axis_[6] > 0);
        LT(js_->axis_[5] > 0);
        RT(js_->axis_[4] > 0);
        lx(double(js_->axis_[0]) / max_value_);
        ly(-double(js_->axis_[1]) / max_value_);
        rx(double(js_->axis_[2]) / max_value_);
        ry(-double(js_->axis_[3]) / max_value_);
    }
private:
	std::unique_ptr<Joystick> js_;
	int max_value_;
};