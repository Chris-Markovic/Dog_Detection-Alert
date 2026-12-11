#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>


//Sends detection screenshot to telegram, image in README.md
void alert(const cv::Mat& frame) {
	std::cout << "Dog detected!\n";
	cv::imwrite("alert.jpg", frame);

	const char* token = std::getenv("TELEGRAM_TOKEN");
	const char* chatId = std::getenv("TELEGRAM_CHAT_ID");
	if (token && chatId) {
		std::string cmd = std::string("curl -s -F chat_id=") + chatId + " -F photo=@alert.jpg https://api.telegram.org/bot" + token + "/sendPhoto > /dev/null &";
		std::system(cmd.c_str());
	}
	std::system("pw-play warning.wav &");
}

int main() {
	cv::VideoCapture cam(0, cv::CAP_V4L2);
	cam.set(cv::CAP_PROP_FRAME_WIDTH, 320);
	cam.set(cv::CAP_PROP_FRAME_HEIGHT, 240);

	cv::dnn::Net net = cv::dnn::readNetFromCaffe("deploy.prototxt", "mobilenet_iter_73000.caffemodel");

	int server = socket(AF_INET, SOCK_STREAM, 0);
	int opt = 1;
	setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
	sockaddr_in addr{};
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = INADDR_ANY;
	addr.sin_port = htons(8080);
	bind(server, (sockaddr*)&addr, sizeof(addr));
	listen(server, 1);

	int frameCount = 0;
	std::vector<cv::Rect> dogs;
	auto lastAlert = std::chrono::steady_clock::now() - std::chrono::seconds(30);

	while (true) {
		int client = accept(server, nullptr, nullptr);
		char buf[1024];
		recv(client, buf, sizeof(buf), 0);

		std::string header = "HTTP/1.1 200 OK\r\n""Content-Type: multipart/x-mixed-replace; boundary=frame\r\n\r\n";
		send(client, header.data(), header.size(), MSG_NOSIGNAL);

		cv::Mat frame;
		std::vector<uchar> jpg;
		while (cam.read(frame)) {
			if (frameCount++ % 10 == 0) {
				dogs.clear();
				net.setInput(cv::dnn::blobFromImage(frame, 0.007843, cv::Size(300, 300), cv::Scalar(127.5, 127.5, 127.5)));
				cv::Mat out = net.forward();
				cv::Mat det(out.size[2], out.size[3], CV_32F, out.ptr<float>());
				for (int i = 0; i < det.rows; i++) {
					//class 12 = dog, confidence above 50% to counnt as a detection
					if ((int)det.at<float>(i, 1) == 12 && det.at<float>(i, 2) > 0.5f) {
						cv::Point p1(det.at<float>(i, 3) * frame.cols, det.at<float>(i, 4) * frame.rows);
						cv::Point p2(det.at<float>(i, 5) * frame.cols, det.at<float>(i, 6) * frame.rows);
						dogs.push_back(cv::Rect(p1, p2));
					}
				}
			}

			for (const auto& d : dogs)
				cv::rectangle(frame, d, cv::Scalar(0, 255, 0), 2);

			//Alert plays only once every 30 seconds so it doesnt spam the sound
			auto now = std::chrono::steady_clock::now();
			if (!dogs.empty() && now - lastAlert > std::chrono::seconds(30)) {
				alert(frame);
				lastAlert = now;
			}

			cv::imencode(".jpg", frame, jpg, {cv::IMWRITE_JPEG_QUALITY, 70});
			std::string part = "--frame\r\nContent-Type: image/jpeg\r\nContent-Length: " + std::to_string(jpg.size()) + "\r\n\r\n";
			if (send(client, part.data(), part.size(), MSG_NOSIGNAL) < 0 || send(client, jpg.data(), jpg.size(), MSG_NOSIGNAL) < 0 || send(client, "\r\n", 2, MSG_NOSIGNAL) < 0)
				break;
		}
		close(client);
	}

}