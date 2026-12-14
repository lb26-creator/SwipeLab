// SPDX-License-Identifier: Apache-2.0
// Handwritten English seed data for the engineering spike, not a trained model.
// The word groups use coarse relative priors. Each example sentence adds
// evidence for a next word given the previous one, two or three words.
#pragma once

namespace seeds {
constexpr char frequent[] =
    "the of to and a in is it you that was for on are with as be at this have or "
    "by from we they what out can do all about if how so my one your me will "
    "when up just more want there time like go get good now know would some then "
    "back need here well no yes not but he she his her has had us who them which "
    "been an were why did two right after new today where only else any";

constexpr char common[] =
    "also really change wrong word words day keep ask talk talked say make read "
    "made start look take think see guess phone typing type money cost "
    "opportunity other anyone everything anything someone again use tap slide "
    "swipe yep love hate than every thanks thank sure happy tomorrow last long "
    "night text month should does understand trying let down fix letter thing "
    "going together much too please while move saw found come car home week name "
    "went late morning three four five family year paying around next work "
    "mother father sister brother help great call people better computer play "
    "song bought leave different hope him wanted test ticket house center mind "
    "child because deep looking dollars fine consider considered total price "
    "wait run business favorite big small high low green blue yellow black white "
    "red nice save less future old young friend best real number something over "
    "most ok okay yeah hey correct already full clear check keyboard choose "
    "weekend food rain fun still water sun watch sent send buy set message space "
    "minute ago cool before bank meeting draft project ready first second "
    "tonight everyone interesting way hard hear give same button free private "
    "true left close open said final hello world meet agreed enough done drive "
    "eat sold stay bad feel code leaving got gave looked tested even always pick "
    "must learn support optional actually pretty likely doubt";

constexpr char occasional[] =
    "Terri abs rose roses flowers garden planted single push workout trained "
    "train sore stretch six pack gym exercises fitness strengthen core upper "
    "lower lift exercise dear texted called named parents visit invited replied "
    "almost view another finally few respond email voted normal speaker hurry "
    "spelling sunny question live heard typed movie music predict dinner drinks "
    "offer received return account profit smells bread butter salt pepper rock "
    "roll internet random sorry misspelled feedback definitely accurate "
    "suggested personal software replaced privacy choice approve deny delivered "
    "Friday Monday Sunday kitchen client revision reply busy plans hungry tired "
    "traffic dog cat yard bring rent stood line without allows hand breakfast "
    "agree later decision spend truth value note fuck fucking shit damn context "
    "sentence arm ice cream "
    "am birthday receive soon sounds worked";

constexpr char examples[] =
    "bread and butter. salt and pepper. work and play. you and me. we talked "
    "about the opportunity cost of the money and everything else. "
    "money and time. time and money. my phone and my computer. this and that. "
    "go and see. one two three. send and receive. text and call. yes and no. "
    "we can meet today and tomorrow. going home and going to work. "
    "i trained my abs. i trained my upper abs. i have sore abs. stretch your abs. "
    "strengthen your abs. train your lower abs. i worked my abs. "
    "the opportunity cost of the money. save the money. where is the money. "
    "spend the money. spend more money. make more money. time is money. "
    "my mother called. call my mother. she is my mother. i love my mother. "
    "i saw her mother. visit your mother. the mother of the child. "
    "how else can i say this. who else is going. what else can i do. "
    "everything else. anyone else. someone else. anything else. where else. "
    "a red rose. a yellow rose. a white rose. she planted a rose. "
    "the price rose. the sun rose. the water rose. "
    "yep i agree. yep sounds good. yep we can. yep we talked about this. "
    "dear terri. please ask terri. her name is terri. my friend terri. "
    "say hello to terri. call terri. hey terri. thank you terri. "
    "my phone. how are you. where are you. are you sure. i am ready. "
    "see you later. have a good day. have a good night. "
    "happy birthday. hello world. i love you. talk to you tomorrow. "
    "thank you. what time is it. i like this. i know. help me. "
    "can we talk. it is a good day. i am going home. on the way. "
    "see you soon. i want to go. i want to know. "
    "i am not sure how else to say this. i hate it.";
} // namespace seeds
