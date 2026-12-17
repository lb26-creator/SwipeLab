// SPDX-License-Identifier: Apache-2.0
// Frozen synthetic prompts. Keep these out of training and tuning.
// The final token of each short message is the intended word.
#include "swipe.h"
#include "seeds.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <fstream>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

extern "C" int original_filtered(const float*,int,const char*,const char*,char*,int);

namespace {
constexpr char prompts[] = R"cases(I can take the first shift
Please check the attachment
They left the package downstairs
My badge stopped working
Should we go ahead
We need another copy
No one is in the office
Is that number right
I have a quick question
Where did you park
Can we get this done
You should be able to log in
Please send me the link
I need it by tomorrow
Can you find the original
The deposit is due today
Who is running the meeting
Is anyone coming back
We missed the deadline
It was good to see you
Just finishing my notes
I will call from the road
Can you forward that email
I have to update the spreadsheet
Can we put this on hold
They want the lowest price
Please bring your computer
Someone took my chair
That should work for us
The conference starts at noon
We need to cut the cost
Did you print the extra pages
Are the changes final
Who is watching the front
We still have enough time
I am stuck on another call
Can I use your charger
I am free after lunch
They sent the wrong size
We can pay by check
Is that the new address
I am heading out now
Please sign at the bottom
Did you get my message
Where do you want to meet
Please keep it simple
Someone is here for the interview
We owe them an answer
I need a second opinion
I thought you were off
We can move it to next week
What happened to our order
Can we change the date
I sent it last night
Should we include the tax
I do not have access
Please send the full list
Can you cover for me
It is under my name
Put it on the calendar
The screen is still black
We have to get their approval
I will be a few minutes late
The numbers look good
You forgot to add shipping
Can you check with the manager
I cannot find the file
Is it okay to start
My phone is about to die
Let me put you on speaker
The customer wants a refund
I have a bad connection
Can I get a receipt
The team is already there
You have the correct version
We may need more people
What did they say
Can you clean up the draft
That makes sense
Can someone please respond
Can you report the issue
I am in the parking lot
Let me know what you think
Can we review the agreement
They need it in writing
That could be a problem
The payment went through
What was the total
I am almost ready
I have not seen that before
We have a new client
The budget is tight
Please confirm the amount
Someone needs to stay
I need your help
Can you make it earlier
I am going to the store
Where are my keys
Did you feed the dog
We have plenty of milk
I left my shoes outside
Can we go home
I want something sweet
The kids are still awake
I miss you so much
That was pretty funny
Come over if you want
Are you feeling better
I am going to bed
I hope it goes well
The water is too cold
I need a little more space
Do we have any bread
My sister is getting married
We are on our way
I think I lost my wallet
We should do that again
My brother got a new job
Can you turn it down
I need to stop for gas
I will be there soon
Where did you get that
The baby needs a bath
Can we watch a movie
That looks really nice
I thought it was going to rain
I forgot my password
There is nothing to eat
Put it in the fridge
Let me tell you something
I have a headache
We can talk later
I would love to go
Someone is at the door
We should take a picture
Is the game still on
I heard it was great
I want to be alone
We are waiting for the train
Save me a seat
This is my favorite song
I will pick you up
Do you have any plans
It feels like summer
I am proud of him
Can you come here
I found it in the kitchen
We need to buy tickets
You should try it
My wife is at work
It is not my fault
I did not know
Are you having fun
I thought we had more
Where did you put the money
I am not sure
We had the best day
I think I broke my glasses
That is all I need
Did you hear the news
This is a long drive
I am so tired
I can bring dinner
I will ask my dad
Can we take a walk
I am looking for my watch
They are getting a new house
I hope you like the gift
You can use mine
Tell her I said hello
I will be at the gym
Are you coming with
How was your trip
Please do not forget
I think the car is fine
We need to leave
Did you bring your jacket
The flight was delayed
I have a dentist appointment
Can you wait a minute
I did not get enough sleep
What do you mean
I am trying to listen
We should invite everyone
What a beautiful morning
Do you remember this
He is a close friend
I need to charge my phone
Did you get the flowers
Please bring some ice
I am sorry about yesterday
That is such a good idea
Do you still want coffee
Are we doing anything tonight
We need one more player
I cannot believe what happened
Can you give me a ride
That sounds like a lot of trouble
I wish I could stay longer
My parents are happy
Let me know when you land
I am glad you called
She is going to school
That was a long time ago
Can we just sit and talk
Is it really that bad
You should get some rest
This is going to be hard
We had a wonderful weekend
Do I have to choose
I think that is everything
I will be right behind
We have the same birthday
I have never been there before
What are you doing
I have to go back inside
Can you send the pictures
We are getting close
I will meet you at the park
Can we please get started
I will see you at breakfast
)cases";

struct Key { float x,y; };
using Trace=std::vector<Key>;
using Path=std::vector<float>;

Trace trace(const std::string& target) {
    const std::array<std::string,3> rows={"qwertyuiop","asdfghjkl","zxcvbnm"};
    Trace keys;
    for (char c:target) {
        for (std::size_t i=0;i<rows.size();++i) {
            const auto j=rows[i].find(c);
            if (j!=std::string::npos)
                keys.push_back({float(j)+(11.f-float(rows[i].size()))*.5f,float(i)+.5f});
        }
    }
    if (target.size()<2 || keys.size()!=target.size()) throw std::runtime_error("bad label");
    return keys;
}

Path path(Trace keys,std::mt19937* rng) {
    Path result;
    auto point=[&](Key k) { result.push_back(k.x); result.push_back(k.y); };
    if (!rng) {
        for (Key k:keys) point(k);
        return result;
    }
    // Use a small common offset plus independent per-key jitter. Clip the
    // corners of turns without moving either endpoint further. All distances
    // are in normalized key units. This is a stress test, not a fitted model.
    auto sample=[&]() { return (float((*rng)()%20001)-10000.f)/10000.f; };
    const float dx=.17f*sample(),dy=.17f*sample();
    for (Key& k:keys) {
        k.x+=dx+.36f*sample();
        k.y+=dy+.36f*sample();
    }
    point(keys.front());
    for (std::size_t i=1;i+1<keys.size();++i) {
        const Key center=keys[i];
        const float radius=.38f+.16f*sample();
        for (Key neighbor:{keys[i-1],keys[i+1]}) {
            const float x=neighbor.x-center.x,y=neighbor.y-center.y;
            const float f=radius/std::max(2.f*radius,std::hypot(x,y));
            point({center.x+x*f,center.y+y*f});
        }
    }
    point(keys.back());
    return result;
}

struct Outcome {
    bool first=false,listed=false;
    long long ns=0;
};
Outcome run(decltype(&kb_rank_filtered) fn,const Path& p,
            const std::string& prefix,const std::string& target) {
    using Clock=std::chrono::steady_clock;
    char buf[256]={};
    const auto start=Clock::now();
    const int n=fn(p.data(),int(p.size()/2),prefix.c_str(),nullptr,buf,sizeof(buf));
    const auto end=Clock::now();
    Outcome out;
    out.ns=std::chrono::duration_cast<std::chrono::nanoseconds>(end-start).count();
    if (buf[sizeof(buf)-1]) throw std::runtime_error("unterminated output");
    std::istringstream result(buf);
    int rows=0;
    for (std::string word;std::getline(result,word);++rows) {
        if (word.empty()) throw std::runtime_error("empty candidate");
        for (char& c:word) if (c>='A' && c<='Z') c=char(c+32);
        if (word==target) {
            out.listed=true;
            out.first|=rows==0;
        }
    }
    if (n<0 || n>3 || rows!=n) throw std::runtime_error("invalid result");
    return out;
}

struct Tally {
    int first=0,listed=0;
    std::vector<long long> times;
    void add(Outcome o) {
        first+=o.first;
        listed+=o.listed;
        times.push_back(o.ns);
    }
    void print() {
        std::sort(times.begin(),times.end());
        std::cout<<" first "<<first<<" top3 "<<listed
                 <<" p50/p95 ns "<<times.at((times.size()-1)/2)
                 <<"/"<<times.at((times.size()*95-1)/100);
    }
};
struct Comparison {
    Tally oldModel,newModel;
    int fixes=0,losses=0;
    void add(Outcome a,Outcome b) {
        oldModel.add(a); newModel.add(b);
        fixes+=!a.first && b.first;
        losses+=a.first && !b.first;
    }
    void print(const char* mode,const char* subset) {
        std::cout<<mode<<" "<<subset<<" n="<<oldModel.times.size()<<" | old";
        oldModel.print();
        std::cout<<" | new";
        newModel.print();
        std::cout<<" | fixes "<<fixes<<" losses "<<losses<<"\n";
    }
};
}

int main(int argc, char** argv) {
    std::set<std::string> original;
    for (auto group:{seeds::frequent,seeds::common,seeds::occasional}) {
        std::istringstream input(group);
        for (std::string word;input>>word;) {
            for (char& c:word) if (c>='A' && c<='Z') c=char(c+32);
            if (word.size()>1) original.insert(word);
        }
    }
    if (original.size()!=443) throw std::runtime_error("expected original 443 swipe targets");
    std::mt19937 rng(295417);
    std::array<std::array<Comparison,3>,2> scores;
    std::set<std::string> targets;
    const bool fresh=argc==2;
    std::ifstream held;
    if (fresh) held.open(argv[1]);
    std::istringstream development(prompts);
    std::istream& examples=fresh ? static_cast<std::istream&>(held) : development;
    const auto begin=std::chrono::steady_clock::now();
    if (kb_prepare()!=1) throw std::runtime_error("dictionary init failed");
    std::cout<<"Index prepare (ms): "
             <<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count()<<"\n";
    int count=0;
    for (std::string line;std::getline(examples,line);++count) {
        if (!line.empty() && line.back()=='\r') line.pop_back();
        auto split=line.rfind(' ');
        if (split==std::string::npos) throw std::runtime_error("missing context");
        auto prefix=line.substr(0,split+1),target=line.substr(split+1);
        targets.insert(target);
        const auto keys=trace(target);
        const int subset=original.count(target)?1:2;
        if (!count) {
            run(original_filtered,path(keys,nullptr),prefix,target);
            run(kb_rank_filtered,path(keys,nullptr),prefix,target);
        }
        for (int trial=0;trial<=8;++trial) {
            auto p=path(keys,trial?&rng:nullptr);
            Outcome oldModel,newModel;
            const bool reverse=(count+trial)%2;
            if (reverse) newModel=run(kb_rank_filtered,p,prefix,target);
            oldModel=run(original_filtered,p,prefix,target);
            if (!reverse) newModel=run(kb_rank_filtered,p,prefix,target);
            auto& group=scores[trial?1:0];
            group[0].add(oldModel,newModel);
            group[subset].add(oldModel,newModel);
        }
    }
    if (count!=(fresh?180:221) || targets.size()!=(fresh?180:219)) throw std::runtime_error("unexpected prompt set");
    std::cout<<count<<" synthetic messages, "<<targets.size()
             <<" distinct targets. Eight correlated variants per target context.\n";
    for (int trial:{0,1}) {
        const auto label=trial?"Perturbed":"Ideal";
        scores[trial][0].print(label,"all");
        scores[trial][1].print(label,"seed");
        scores[trial][2].print(label,"outside seed");
    }
}
