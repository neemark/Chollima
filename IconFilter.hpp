#pragma once
#include <algorithm>
#include <charconv>
#include <string>
#include <vector>

// Parse once when the list changes. Drawing only needs a numeric lookup.
class IconFilter {
    std::string source;
    std::vector<int> excluded;
public:
    void set(std::string const& text){
        if(text==source)return;
        source=text;
        excluded.clear();
        size_t start=0;
        while((start=text.find_first_not_of(" ,;",start))!=std::string::npos){
            auto end=text.find_first_of(" ,;",start);
            if(end==std::string::npos)end=text.size();
            int id=0;
            auto last=text.data()+end;
            auto result=std::from_chars(text.data()+start,last,id);
            if(result.ec==std::errc{} && result.ptr==last && id>0)excluded.push_back(id);
            start=end;
        }
        std::sort(excluded.begin(),excluded.end());
    }
    bool allows(int id)const{
        return excluded.empty() || !std::binary_search(excluded.begin(),excluded.end(),id);
    }
};
