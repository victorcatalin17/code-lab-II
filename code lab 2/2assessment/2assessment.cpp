#include<iostream>
#include<string>
#include<iostream>
#include<string>
#include<vector>
#include<ctime>
#include<cstdlib>
#include<fstream>
using namespace std;

int main(){
    srand(time(0)); // Make the random choice different each run.
    vector<string> setup;
    vector<string> punchline;

    ifstream file("randomJokes.txt"); // Open the file containg the jokes.
    if(!file){
        cout<<"Error opening file"<<endl;
        return 1;
    }

    string line;
    while(getline(file,line)){
        size_t pos=line.find('?');
        if(pos==string::npos){
            continue; // Skip lines without a question mark.
        }
        setup.push_back(line.substr(0,pos+1));
        punchline.push_back(line.substr(pos+1));
    }
    // Check if any valid jokes were found 
    if(setup.empty()){
        cout<<"No jokes found in the file"<<endl;
        return 1;
    }
   // Keep asking the user until they choose to quit
    string input;
    while(true){
        cout<<"Type \"Alexa, tell me a joke\" or \"quit\": ";
        getline(cin,input);

        if(input=="quit"){
            cout<<"Goodbye!"<<endl;
            break;
        }else if(input=="Alexa,tell me a joke"){
            size_t i=rand()%setup.size();
            cout<<setup[i]<<endl;
            cout<<"(Press Enter to see the punchline)";
            getline(cin,input);
            cout<<punchline[i]<<endl;
        }else{
            cout<<"Invalid input. Please try again."<<endl;
        }
    }
    return 0;
}