// Included in Instrument. The user's own chord progressions, one JSON file each, beside their other presets.
// Favourites and recents belong to this computer, like the preset folder choice.
static constexpr int maxProgressionBytes=65536;
File progressionFolder()const{return presetRoot.getChildFile("Chord Progressions");}
static File chordPreference(){return presetPreference().getSiblingFile("chord-library.json");}
static bool progressionName(const String& name){return name.isNotEmpty()&&name.length()<=80&&File::createLegalFileName(name)==name&&name!="."&&name!="..";}
var chordLibrary()const{
 auto out=JSON::parse(R"({"user":[],"favourites":[],"recents":[]})");
 Array<var> user;auto files=progressionFolder().findChildFiles(File::findFiles,false,"*.json");files.sort();
 for(auto& f:files){
  if(user.size()>=1000)break;
  if(f.getSize()>maxProgressionBytes)continue;
  auto data=JSON::parse(f);if(!data["rows"].isArray())continue; // not one of ours
  auto o=JSON::parse("{}");o.getDynamicObject()->setProperty("name",f.getFileNameWithoutExtension());o.getDynamicObject()->setProperty("data",data);user.add(o);
 }
 out.getDynamicObject()->setProperty("user",user);
 auto pref=chordPreference();
 if(pref.existsAsFile()&&pref.getSize()<=maxProgressionBytes){auto p=JSON::parse(pref);for(auto k:{"favourites","recents"})if(p[k].isArray())out.getDynamicObject()->setProperty(k,p[k]);}
 return out;
}
bool saveProgression(const String& name,const var& data,bool replace){
 changed=true;
 if(!progressionName(name)){status="Choose another progression name";return false;}
 const auto text=JSON::toString(data);
 if(!data["rows"].isArray()||text.getNumBytesAsUTF8()>size_t(maxProgressionBytes)){status="Could not save progression";return false;}
 if(presetRoot!=defaultPresets()&&!presetRoot.isDirectory()){status="Preset folder unavailable. Reconnect it or choose another folder.";return false;}
 auto f=progressionFolder().getChildFile(name+".json");
 if(f.existsAsFile()&&!replace){status="Progression already exists";return false;}
 if(progressionFolder().createDirectory().failed()||!f.replaceWithText(text)){status="Could not save progression";return false;}
 status="Saved progression "+name;return true;
}
bool deleteProgression(const String& name){
 changed=true;if(!progressionName(name))return false;
 auto f=progressionFolder().getChildFile(name+".json");
 if(!f.existsAsFile()||!f.moveToTrash()){status="Could not delete progression";return false;}
 status="Moved progression "+name+" to the Bin";return true;
}
void saveChordPreferences(const var& p){
 auto out=JSON::parse("{}");
 for(auto k:{"favourites","recents"}){Array<var> list;for(int i=0;i<jmin(500,p[k].size());++i)if(p[k][i].isString())list.add(p[k][i].toString().substring(0,100));out.getDynamicObject()->setProperty(k,list);}
 auto f=chordPreference();f.getParentDirectory().createDirectory();f.replaceWithText(JSON::toString(out));
}
