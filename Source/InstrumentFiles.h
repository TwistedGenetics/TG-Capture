// Instrument state uses the same archive as host state, without the host int length argument.
bool instrumentFile(File f,bool writing,bool linked){
    MemoryBlock bytes;
    try{
        if(writing){
            if(linked){
                if(model["path"].toString().isNotEmpty()&&!source.existsAsFile())return false;
                auto list=model["zones"];for(int i=0;i<list.size();++i)
                    if(!File(list[i]["path"].toString()).existsAsFile())return false;
            }
            if(!saveState(bytes,!linked,true))return false;
            TemporaryFile temp(f);
            if(!temp.getFile().replaceWithData(bytes.getData(),bytes.getSize()))return false;
            return temp.overwriteTargetFileWithTemporary();
        }
        if(!f.loadFileAsData(bytes))return false;
        return readState(bytes.getData(),bytes.getSize(),true);
    }catch(const std::bad_alloc&){return false;}
}
