#include <iostream>
#include <random>
#include "TrafficLight.h"

/* Implementation of class "MessageQueue" */


template <typename T>
T MessageQueue<T>::receive()
{
    // FP.5a : The method receive should use std::unique_lock<std::mutex> and _condition.wait() 
    // to wait for and receive new messages and pull them from the queue using move semantics. 
    // The received object should then be returned by the receive function. 
  
    std::unique_lock<std::mutex> uLock(_mutex); // locked until scope exit
    // wait unlocks, suspends and relocks before return (must be unique_lock
    // and not just lock_guard)
    _cond.wait(uLock, [this] { return !_queue.empty(); }); // lambda captures <this>

    T msg = std::move(_queue.back()); // use move semantics to eliminate copying
    _queue.pop_back(); 

  return msg;
}

template <typename T>
void MessageQueue<T>::send(T &&msg)
{
    // FP.4a : The method send should use the mechanisms std::lock_guard<std::mutex> 
    // as well as _condition.notify_one() to add a new message to the queue and afterwards send a notification.
    // push & notify under lock, released on scope exit
    std::lock_guard<std::mutex> uLock(_mutex);
    _queue.push_back(std::move(msg));
    _cond.notify_one(); // wake only 1 waiter, if a waiter exists
}

/* Implementation of class "TrafficLight" */

TrafficLight::TrafficLight()
{
    _currentPhase = TrafficLightPhase::kRed;
}


void TrafficLight::waitForGreen()
{
  
    // FP.5b : add the implementation of the method waitForGreen, in which an infinite while-loop 
    // runs and repeatedly calls the receive function on the message queue. 
    // Once it receives TrafficLightPhase::green, the method returns.
    for (;;) {
        TrafficLightPhase message = _queue.receive();
	if (message == TrafficLightPhase::kGreen) return;
	std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

TrafficLightPhase TrafficLight::getCurrentPhase()
{
    return _currentPhase;
}

void TrafficLight::simulate()
{
    // FP.2b : Finally, the private method „cycleThroughPhases“ should be started in a thread when the public method „simulate“ is called. To do this, use the thread queue in the base class. 
    threads.emplace_back(std::thread(&TrafficLight::cycleThroughPhases, this));
}

// virtual function which is executed in a thread
void TrafficLight::cycleThroughPhases()
{
    // FP.2a : Implement the function with an infinite loop that measures the time between two loop cycles 
    // and toggles the current phase of the traffic light between red and green and sends an update method 
    // to the message queue using move semantics. The cycle duration should be a random value between 4 and 6 seconds. 
    // Also, the while-loop should use std::this_thread::sleep_for to wait 1ms between two cycles. 
    
    std::random_device rd;
    std::mt19937 mt(rd()); // mt => "mersenne twister"
    // distribution object over [4000, 6000] (iow btw 4 & 6 seconds), type is double
    std::uniform_real_distribution<double> dist(4000, 6000);
    long cycleTime = dist(mt);

    auto t_0 = std::chrono::steady_clock::now();

    while (true) {
      // steady_clock allows time differences to remain correct if system time
      // changes between measurements
      auto t_now = std::chrono::steady_clock::now();
      auto t_diff = t_now - t_0;
      auto t_delta_ms = std::chrono::duration_cast<std::chrono::milliseconds>(t_diff).count();

      if (t_delta_ms >= cycleTime) {

	// red -> green -> red ->...
	if (_currentPhase == TrafficLightPhase::kGreen)
	  _currentPhase = TrafficLightPhase::kRed;
	else if (_currentPhase == TrafficLightPhase::kRed)
	  _currentPhase = TrafficLightPhase::kGreen;

	// Send update method to the message queue using move semantics
	// move semantics drives && decl in send method
	_queue.send(std::move(_currentPhase));

	t_0 = std::chrono::steady_clock::now(); // reset t0 to now
	cycleTime = dist(mt);                   // get new rand# btwn 4 & 6 secs
      }

      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

