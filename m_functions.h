#include <thread>
#include <iostream>
#include <sstream>
#include <string>

const std::string C_handshake = "<HANDSHAKE>";
const std::string C_unknown = "<UNKNOWN>";
const std::string C_command = "<START COMMAND>";
const std::string C_stream = "<STREAM>";
const std::string C_commandOK = "<COMMAND OK>";
const std::string C_end = "<END>";
const std::string C_OK = "<OK>";
const std::string C_read_osd = "<READ_OSD>";
const std::string C_write_osd = "<WRITE_OSD>";
const std::string C_osd = "<OSD>";

std::thread* stream_thread = nullptr;
std:: string command;

void splitString(std::string& input, char delimiter,
                 std::string arr[], int& index)
{
    std::istringstream stream(input);

    std::string token;
    while (std::getline(stream, token, delimiter)) {
        arr[index++] = token;
    }
}

void start_stream(std::string ip, std::string port, bool on){
    if(stream_thread != nullptr || !on){
	std::string kill_cmd = "kill $(pgrep -f 'port=" + port + "')";
	std::system(kill_cmd.data());

	if(stream_thread != nullptr){
	    if(stream_thread->joinable())
		stream_thread->join();
	    delete stream_thread;
	    stream_thread = nullptr;
	}
    }
    if(!on){
	return;
    }
//    command = "/usr/bin/gst-launch-1.0 -v v4l2src device=/dev/video0 ";
//    command += "! \"image/jpeg,width=720,height=480,framerate=25/1\" ";
//    command += "! rtpjpegpay ";
//    command += "! udpsink ";
//    command += "host=" + ip;
//    command += "port=" + port;

    command = "/usr/bin/gst-launch-1.0 rtspsrc location='rtsp://admin:CenturiaUA@192.168.1.11:554/cam/realmonitor?channel=1&subtype=1'";
    command += " latency=0 protocols=udp ! rtph264depay ! h264parse ! rtph264pay config-interval=1 pt=96 ! udpsink";
    command += " host=" + ip;
    command += " port=" + port;
    command += " sync=false async=false";
    command += " 2>&1";
    stream_thread = new std::thread([](){
	system(command.data());
    });
    stream_thread->detach();

}

std::string run(const std::string& command, bool no_sh = false){
    std::string l_command(command);
    std::string data;
    FILE * stream;
    char buffer[100];

    if(!no_sh){
        l_command.append(".sh 2>&1");
    }
   std::cout<<"run: "<<l_command<<std::endl;

    stream = popen(l_command.data(), "r");

    if (stream) {
        while (!feof(stream))
            if (fgets(buffer, 100, stream) != NULL) {
                data.append(buffer);
            }
        pclose(stream);
    }
    return data;
}

void handle_command(const std::string& command){
    std::string cmd = command.substr(C_command.size(), command.size()-C_command.size());
    cmd = cmd.substr(0, cmd.size()-C_end.size());
    std::replace( cmd.begin(), cmd.end(), ' ', '/');
    std::string res = run(cmd);
    std::cout<<"Handle command "<<cmd<<" res:"<<res<<std::endl;

}

const std::string C_osd_filename = "osd.conf";

std::string read_osd(){
    std::string osd_data = run("cat "+C_osd_filename, true);
    if(osd_data.size() >= C_OK.size() && osd_data.substr(0, C_OK.size()) == C_OK){
        return osd_data;
    }
    return "";
}

void write_osd(std::string& command){
    run("rm "+C_osd_filename, true);
    std::string write_cmd = "echo \"";

    std::string data = command.substr(C_write_osd.size(), command.size()-C_write_osd.size());
    data = data.substr(0, data.size()-C_end.size());
    
    write_cmd.append(C_OK);
    write_cmd.append("\n");
    write_cmd.append(data);
    write_cmd.append("\">>");
    write_cmd.append(C_osd_filename);

    std::cout<<write_cmd<<std::endl;

    run(write_cmd, true);
}