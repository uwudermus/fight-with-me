#include "FWM/Paths.h"
#include <cstdio>
using namespace FWM; using namespace FWM::Paths;
static int bad=0,ran=0;
#define CHECK(x) do{++ran;if(!(x)){++bad;std::printf("FAIL %d: %s\n",__LINE__,#x);}}while(0)
static Block Buy(Record& r,Role role,Ability a){return Learn(r,role,static_cast<std::size_t>(IndexOf(role,a)),999);}
int main(){
 Record r=Fresh(); r.peak=50;
 // Every ability and perk on a tree has exactly one home.
 for(std::size_t p=0;p<kRoles;++p)for(const auto& n:PathOf(static_cast<Role>(p)))if(!n.Empty()){
  CHECK(HomeOf(n.perk)==static_cast<Role>(p)); if(n.kind==Kind::kAbility)CHECK(HomeOf(n.ability)==static_cast<Role>(p));}
 // Disarm (Fighter) + Volley (Archer) + Taunt (Tank), carried at once.
 CHECK(Buy(r,Role::kFighter,Ability::kDisarm)==Block::kNone);
 CHECK(Buy(r,Role::kArcher,Ability::kVolley)==Block::kNone);
 CHECK(Buy(r,Role::kTank,Ability::kTaunt)==Block::kNone);
 CHECK((r.loadout==std::array{Ability::kDisarm,Ability::kVolley,Ability::kTaunt}));
 // A fourth is learned but waits outside; it can be put in.
 CHECK(Buy(r,Role::kBruiser,Ability::kWarCry)==Block::kNone);
 CHECK(r.loadout[2]==Ability::kTaunt);
 CHECK(EquipAny(r,2,Ability::kWarCry)==Block::kNone && r.loadout[2]==Ability::kWarCry);
 CHECK(EquipAny(r,0,Ability::kVolley)==Block::kNone && r.loadout[0]==Ability::kVolley && r.loadout[1]==Ability::kDisarm);
 CHECK(EquipAny(r,3,Ability::kVolley)==Block::kBadNode);
 CHECK(EquipAny(r,0,Ability::kHeal)==Block::kNotLearned);
 CHECK(EquipAny(r,0,Ability::kGlory)==Block::kBadNode);
 CHECK(RankAnywhere(r,Ability::kDisarm)==1 && RankAnywhere(r,Ability::kHeal)==0);
 // Save and load.
 Vitals::Own lydia{1400,50,150};
 CHECK(Vitals::Move(lydia,r.shift,Vitals::Vital::kHealth,Vitals::Vital::kStamina,400)==400);
 CHECK(r.shift.health==-400&&r.shift.stamina==400&&Vitals::Balanced(r.shift));
 const Entry e[]{{7,r}}; const auto bytes=Encode(e); auto back=Decode(bytes,kRecordVersion);
 CHECK(back.size()==1&&back[0].second==r);
 CHECK(!Repair(back[0].second,999)&&back[0].second==r);
 // Cut short at any byte: never crashes, never keeps an uneven split.
 for(std::size_t n=0;n<bytes.size();++n)for(auto& x:Decode(std::span(bytes).first(n),kRecordVersion))CHECK(Vitals::Balanced(x.second.shift));
 // A save from 1.2 (version 5): same bytes without the new tail.
 {auto old=r; old.loadout={}; old.shift={}; const Entry o[]{{7,old}}; auto b=Encode(o); b.resize(b.size()-(4+4+1+3+12));
  auto m=Decode(b,5); CHECK(m.size()==1&&m[0].second.ranks==old.ranks&&m[0].second.shift==Vitals::Shift{});
  CHECK(m[0].second.loadout[0]!=Ability::kNone&&m[0].second.loadout[2]!=Ability::kNone&&!Repair(m[0].second,999));}
 // Giving Volley back drops only Volley.
 CHECK(Forget(r,Role::kArcher,static_cast<std::size_t>(IndexOf(Role::kArcher,Ability::kVolley)))==Block::kNone);
 CHECK(r.loadout[0]==Ability::kNone&&r.loadout[1]==Ability::kDisarm&&r.loadout[2]==Ability::kWarCry);
 Reset(r,Role::kFighter); CHECK(r.loadout[1]==Ability::kNone&&r.loadout[2]==Ability::kWarCry);
 // Vitals floors, and back to where they were.
 {Vitals::Shift s; CHECK(Vitals::Move(lydia,s,Vitals::Vital::kHealth,Vitals::Vital::kMagicka,99999)==1300);
  CHECK(Vitals::Move(lydia,s,Vitals::Vital::kHealth,Vitals::Vital::kStamina,1)==0);
  CHECK(Vitals::Move(lydia,s,Vitals::Vital::kMagicka,Vitals::Vital::kHealth,1300)==1300&&s==Vitals::Shift{});
  CHECK(Vitals::Move(lydia,s,Vitals::Vital::kHealth,Vitals::Vital::kHealth,5)==0);}
 std::printf("%d checks, %d failed\n",ran,bad); return bad!=0;}
