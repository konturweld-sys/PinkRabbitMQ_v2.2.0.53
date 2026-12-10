#include "RabbitMQClient.h"
#include "Utils.h"
#include <mutex>
#include <atomic>
#include <chrono>
#include <nlohmann/json.hpp>
#if defined(__linux__)
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <thread>
typedef struct addrinfo AINFO;
#else
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdio.h>
typedef ADDRINFOA AINFO;
#endif

using json = nlohmann::json;

void RabbitMQClient::connectImpl(Biterp::CallContext& ctx) {
	std::string host = ctx.stringParamUtf8();
	uint16_t port = ctx.intParam();
	std::string user = ctx.stringParamUtf8();
	std::string pwd = ctx.stringParamUtf8();
	std::string vhost = ctx.stringParamUtf8();
	ctx.skipParam();
	bool ssl = ctx.boolParam();
	int timeout = ctx.intParam();

	if (host.empty()) {
		throw Biterp::Error("Empty hostname not allowed");
	}

	AINFO* _info = nullptr;
	auto code = getaddrinfo(host.c_str(), nullptr, nullptr, &_info);
	if (code) {
		throw Biterp::Error("Wrong hostname: ") << host;
	}
	freeaddrinfo(_info);

	AMQP::Address address(host, port, AMQP::Login(user, pwd), vhost, ssl);

	std::lock_guard<std::mutex> publishLock(_publishMutex);
	resetPublisherState();
	connection.reset(nullptr);
	clear();
	connection.reset(new Connection(address, timeout));
	try {
		connection->connect();
	}
	catch (std::exception&) {
		connection.reset(nullptr);
		throw;
	}
}


void RabbitMQClient::declareExchangeImpl(Biterp::CallContext& ctx) {
	checkConnection();

	std::string name = ctx.stringParamUtf8();
	std::string type = ctx.stringParamUtf8();
	bool onlyCheckIfExists = ctx.boolParam();
	bool durable = ctx.boolParam();
	bool autodelete = ctx.boolParam();
	std::string propsJson = ctx.stringParamUtf8();

	AMQP::ExchangeType topic = AMQP::ExchangeType::topic;
	if (type == "topic") {
		topic = AMQP::ExchangeType::topic;
	}
	else if (type == "fanout") {
		topic = AMQP::ExchangeType::fanout;
	}
	else if (type == "direct") {
		topic = AMQP::ExchangeType::direct;
	}
	else {
		throw Biterp::Error("Exchange type not supported: " + type);
	}

	AMQP::Table args = headersFromJson(propsJson);
	{
		connection->channel()
			->declareExchange(name, topic, (onlyCheckIfExists ? AMQP::passive : 0) | (durable ? AMQP::durable : 0) | (autodelete ? AMQP::autodelete : 0), args)
			.onSuccess([this]()
				{
					connection->loopbreak();
				})
			.onError([this](const char* message)
				{
					connection->loopbreak(message);
				});
	}
	connection->loop();
}


void RabbitMQClient::deleteExchangeImpl(Biterp::CallContext& ctx) {
	checkConnection();

	std::string name = ctx.stringParamUtf8();
	bool ifunused = ctx.boolParam();
	{
		connection->channel()
			->removeExchange(name, (ifunused ? AMQP::ifunused : 0))
			.onSuccess([this]()
				{
					connection->loopbreak();
				})
			.onError([this](const char* message)
				{
					connection->loopbreak(message);
				});
	}
	connection->loop();
}

void RabbitMQClient::declareQueueImpl(Biterp::CallContext& ctx) {
	checkConnection();

	std::string name = ctx.stringParamUtf8();
	bool onlyCheckIfExists = ctx.boolParam();
	bool durable = ctx.boolParam();
	bool exclusive = ctx.boolParam();
	bool autodelete = ctx.boolParam();
	uint16_t maxPriority = ctx.intParam();
	std::string propsJson = ctx.stringParamUtf8();

	AMQP::Table args = headersFromJson(propsJson);
	if (maxPriority != 0) {
		args.set("x-max-priority", maxPriority);
	}
	{
		connection->channel()
			->declareQueue(name, (onlyCheckIfExists ? AMQP::passive : 0) | (durable ? AMQP::durable : 0) | (exclusive ? AMQP::exclusive : 0) | (autodelete ? AMQP::autodelete : 0), args)
			.onSuccess([this]()
				{
					connection->loopbreak();
				})
			.onError([this](const char* message)
				{
					connection->loopbreak(message);
				});
	}
	connection->loop();
	ctx.setStringResult(u16Converter.from_bytes(name));
}


void RabbitMQClient::deleteQueueImpl(Biterp::CallContext& ctx) {
	checkConnection();

	std::string name = ctx.stringParamUtf8();
	bool ifunused = ctx.boolParam();
	bool ifempty = ctx.boolParam();
	{
		connection->channel()
			->removeQueue(name, (ifunused ? AMQP::ifunused : 0) | (ifempty ? AMQP::ifempty : 0))
			.onSuccess([this]()
				{
					connection->loopbreak();
				})
			.onError([this](const char* message)
				{
					connection->loopbreak(message);
				});
	}
	connection->loop();
}

void RabbitMQClient::bindQueueImpl(Biterp::CallContext& ctx) {
	checkConnection();

	std::string queue = ctx.stringParamUtf8();
	std::string exchange = ctx.stringParamUtf8();
	std::string routingKey = ctx.stringParamUtf8();
	std::string propsJson = ctx.stringParamUtf8();

	AMQP::Table args = headersFromJson(propsJson);
	{
		connection->channel()
			->bindQueue(exchange, queue, routingKey, args)
			.onSuccess([this]()
				{
					connection->loopbreak();
				})
			.onError([this](const char* message)
				{
					connection->loopbreak(message);
				});
	}
	connection->loop();
}

void RabbitMQClient::unbindQueueImpl(Biterp::CallContext& ctx) {
	checkConnection();

	std::string queue = ctx.stringParamUtf8();
	std::string exchange = ctx.stringParamUtf8();
	std::string routingKey = ctx.stringParamUtf8();
	{
		connection->channel()
			->unbindQueue(exchange, queue, routingKey)
			.onSuccess([this]()
				{
					connection->loopbreak();
				})
			.onError([this](const char* message)
				{
					connection->loopbreak(message);
				});
	}
	connection->loop();
}



void RabbitMQClient::basicPublishImpl(Biterp::CallContext& ctx) {
	checkConnection();

	std::string exchange = ctx.stringParamUtf8();
	std::string routingKey = ctx.stringParamUtf8();
	std::string message = ctx.stringParamUtf8();
	ctx.skipParam();
	bool persistent = ctx.boolParam();
	std::string propsJson = ctx.stringParamUtf8();

	AMQP::Table args = headersFromJson(propsJson);

	AMQP::Envelope envelope(message.c_str(), strlen(message.c_str()));
	if (!msgProps[CORRELATION_ID].empty()) envelope.setCorrelationID(msgProps[CORRELATION_ID]);
	if (!msgProps[MESSAGE_ID].empty()) envelope.setMessageID(msgProps[MESSAGE_ID]);
	if (!msgProps[TYPE_NAME].empty()) envelope.setTypeName(msgProps[TYPE_NAME]);
	if (!msgProps[APP_ID].empty()) envelope.setAppID(msgProps[APP_ID]);
	if (!msgProps[CONTENT_ENCODING].empty()) envelope.setContentEncoding(msgProps[CONTENT_ENCODING]);
	if (!msgProps[CONTENT_TYPE].empty()) envelope.setContentType(msgProps[CONTENT_TYPE]);
	if (!msgProps[USER_ID].empty()) envelope.setUserID(msgProps[USER_ID]);
	if (!msgProps[CLUSTER_ID].empty()) envelope.setClusterID(msgProps[CLUSTER_ID]);
	if (!msgProps[EXPIRATION].empty()) envelope.setExpiration(msgProps[EXPIRATION]);
	if (!msgProps[REPLY_TO].empty()) envelope.setReplyTo(msgProps[REPLY_TO]);
	if (priority != 0) envelope.setPriority(priority);
	if (persistent) { envelope.setDeliveryMode(2); }
	envelope.setHeaders(headersFromJson(propsJson));
	{
		AMQP::Channel* ch = connection->channel();
		ch->startTransaction();
		ch->publish(exchange, routingKey, envelope);
		ch->commitTransaction()
			.onSuccess([this]()
				{
					connection->loopbreak();
				})
			.onError([this](const char* message)
				{
					connection->loopbreak(message);
				});
	}
	connection->loop();
}


void RabbitMQClient::basicPublishConfirmedImpl(Biterp::CallContext& ctx) {
	std::string exchange = ctx.stringParamUtf8();
	std::string routingKey = ctx.stringParamUtf8();
	std::string message = ctx.stringParamUtf8();
	ctx.skipParam();
	bool persistent = ctx.boolParam();
	std::string propsJson = ctx.stringParamUtf8();
	bool mandatory = ctx.boolParam();

	std::lock_guard<std::mutex> publishLock(_publishMutex);
	checkConnection();

	if (publisherChannelUncertain) {
		throw Biterp::Error("Publisher confirmation state is uncertain. Reconnect before publishing another message.");
	}

	static std::atomic<uint64_t> publishSequence{ 0 };
	std::string publishMessageId = msgProps[MESSAGE_ID];
	if (publishMessageId.empty()) {
		const auto timestamp = std::chrono::high_resolution_clock::now().time_since_epoch().count();
		publishMessageId = "pink-" + std::to_string(timestamp) + "-" + std::to_string(++publishSequence);
	}

	AMQP::Envelope envelope(message.data(), message.size());
	if (!msgProps[CORRELATION_ID].empty()) envelope.setCorrelationID(msgProps[CORRELATION_ID]);
	if (!msgProps[TYPE_NAME].empty()) envelope.setTypeName(msgProps[TYPE_NAME]);
	if (!msgProps[APP_ID].empty()) envelope.setAppID(msgProps[APP_ID]);
	if (!msgProps[CONTENT_ENCODING].empty()) envelope.setContentEncoding(msgProps[CONTENT_ENCODING]);
	if (!msgProps[CONTENT_TYPE].empty()) envelope.setContentType(msgProps[CONTENT_TYPE]);
	if (!msgProps[USER_ID].empty()) envelope.setUserID(msgProps[USER_ID]);
	if (!msgProps[CLUSTER_ID].empty()) envelope.setClusterID(msgProps[CLUSTER_ID]);
	if (!msgProps[EXPIRATION].empty()) envelope.setExpiration(msgProps[EXPIRATION]);
	if (!msgProps[REPLY_TO].empty()) envelope.setReplyTo(msgProps[REPLY_TO]);
	if (priority != 0) envelope.setPriority(priority);
	if (persistent) envelope.setDeliveryMode(2);
	envelope.setHeaders(headersFromJson(propsJson));
	envelope.setMessageID(publishMessageId);

	auto makeResult = [&](const PublishState& state) {
		json result;
		result["status"] = state.status;
		result["messageId"] = state.messageId;
		result["mandatory"] = mandatory;

		if (state.status == "confirmed" || state.status == "returned") {
			result["publisherConfirmed"] = true;
		}
		else if (state.status == "nack") {
			result["publisherConfirmed"] = false;
		}
		else {
			result["publisherConfirmed"] = nullptr;
		}

		if (state.status == "returned") {
			result["routed"] = false;
		}
		else if (state.status == "confirmed" && mandatory) {
			result["routed"] = true;
		}
		else {
			result["routed"] = nullptr;
		}

		result["outcomeCertain"] = state.status == "confirmed"
			|| state.status == "returned"
			|| state.status == "nack";
		result["returnCode"] = state.status == "returned" ? json(state.returnCode) : json(nullptr);
		result["returnText"] = state.returnText;
		if (!state.error.empty()) result["error"] = state.error;
		return result.dump();
	};

	AMQP::Channel* channel = connection->channel();
	if (!publisherChannel) {
		publisherChannel.reset(new AMQP::Reliable<>(*channel));
		channel->recall().onReturned([this](const AMQP::Message& returnedMessage, int16_t code, const std::string& description) {
			std::lock_guard<std::mutex> stateLock(_publishStateMutex);
			if (!activePublishState || activePublishState->terminal) return;
			if (returnedMessage.messageID() != activePublishState->messageId) return;
			activePublishState->returned = true;
			activePublishState->returnCode = code;
			activePublishState->returnText = description;
		});
	}

	if (!publisherConfirmReady) {
		auto confirmState = std::make_shared<PublishState>();
		confirmState->messageId = publishMessageId;
		confirmState->status = "confirm_select_pending";

		auto finishConfirm = [this, confirmState](const std::string& status, const std::string& error) {
			std::lock_guard<std::mutex> stateLock(_publishStateMutex);
			if (confirmState->terminal) return;
			confirmState->status = status;
			confirmState->error = error;
			confirmState->terminal = true;
			if (connection) connection->loopbreak();
		};

		channel->confirmSelect()
			.onSuccess([finishConfirm]() {
				finishConfirm("ready", "");
			})
			.onError([finishConfirm](const char* error) {
				finishConfirm("confirm_select_error", error ? error : "Publisher confirm-select failed");
			});

		try {
			connection->loop();
		}
		catch (const std::exception& error) {
			confirmState->status = "timeout";
			confirmState->error = error.what();
			confirmState->terminal = true;
			publisherChannelUncertain = true;
			ctx.setStringResult(u16Converter.from_bytes(makeResult(*confirmState)));
			return;
		}

		if (confirmState->status != "ready") {
			publisherChannelUncertain = true;
			ctx.setStringResult(u16Converter.from_bytes(makeResult(*confirmState)));
			return;
		}
		publisherConfirmReady = true;
	}

	auto state = std::make_shared<PublishState>();
	state->messageId = publishMessageId;
	state->status = "publish_pending";
	{
		std::lock_guard<std::mutex> stateLock(_publishStateMutex);
		activePublishState = state;
	}

	auto completePublish = [this, state](const std::string& status, const std::string& error) {
		std::lock_guard<std::mutex> stateLock(_publishStateMutex);
		if (state->terminal) return;
		state->status = status;
		state->error = error;
		state->terminal = true;
		if (connection) connection->loopbreak();
	};

	publisherChannel->publish(exchange, routingKey, envelope, mandatory ? AMQP::mandatory : 0)
		.onAck([this, state]() {
			std::lock_guard<std::mutex> stateLock(_publishStateMutex);
			if (state->terminal) return;
			state->status = state->returned ? "returned" : "confirmed";
			state->terminal = true;
			if (connection) connection->loopbreak();
		})
		.onNack([completePublish]() {
			completePublish("nack", "");
		})
		.onLost([this, state]() {
			std::lock_guard<std::mutex> stateLock(_publishStateMutex);
			if (!state->terminal) state->lost = true;
		})
		.onError([completePublish](const char* error) {
			completePublish("lost", error ? error : "Publisher confirmation lost");
		});

	try {
		connection->loop();
	}
	catch (const std::exception& error) {
		std::lock_guard<std::mutex> stateLock(_publishStateMutex);
		if (!state->terminal) {
			state->status = std::string(error.what()) == "AMQP server timeout error" ? "timeout" : "error";
			state->error = error.what();
			state->terminal = true;
		}
	}

	PublishState resultState;
	{
		std::lock_guard<std::mutex> stateLock(_publishStateMutex);
		if (activePublishState == state) activePublishState.reset();
		resultState = *state;
	}

	if (resultState.status == "lost"
		|| resultState.status == "timeout"
		|| resultState.status == "error"
		|| resultState.status.empty()) {
		publisherChannelUncertain = true;
	}

	ctx.setStringResult(u16Converter.from_bytes(makeResult(resultState)));
}


void RabbitMQClient::basicConsumeImpl(Biterp::CallContext& ctx) {
	checkConnection();
	std::string queue = ctx.stringParamUtf8();
	std::string consumerId = ctx.stringParamUtf8(true);
	bool noconfirm = ctx.boolParam();
	bool exclusive = ctx.boolParam();
	int selectSize = ctx.intParam();
	std::string propsJson = ctx.stringParamUtf8();

	AMQP::Table args = headersFromJson(propsJson, true);
	std::string result;
	{
		AMQP::Channel* channel = connection->readChannel();
		channel->setQos(selectSize);
		channel->consume(queue, consumerId, (noconfirm ? AMQP::noack : 0) | (exclusive ? AMQP::exclusive : 0), args)
			.onSuccess([this, &result, channel](const std::string& tag)
				{
					result = tag;
					LOGI("Consumer created " + tag);
					{
						std::lock_guard<std::mutex> lock(_mutex);
						consumers.push_back(tag);
						consumerError.clear();
						consumeChannel = channel;
					}
					connection->loopbreak();
				})
			.onMessage([this](const AMQP::Message& message, uint64_t deliveryTag, bool redelivered)
				{
					LOGI("Consume new message arrived");
					MessageObject msgOb;
					msgOb.body.assign(message.body(), message.bodySize());
					msgOb.msgProps[CORRELATION_ID] = message.correlationID();
					msgOb.msgProps[TYPE_NAME] = message.typeName();
					msgOb.msgProps[MESSAGE_ID] = message.messageID();
					msgOb.msgProps[APP_ID] = message.appID();
					msgOb.msgProps[CONTENT_ENCODING] = message.contentEncoding();
					msgOb.msgProps[CONTENT_TYPE] = message.contentType();
					msgOb.msgProps[USER_ID] = message.userID();
					msgOb.msgProps[CLUSTER_ID] = message.clusterID();
					msgOb.msgProps[EXPIRATION] = message.expiration();
					msgOb.msgProps[REPLY_TO] = message.replyTo();
					msgOb.messageTag = deliveryTag;
					msgOb.priority = message.priority();
					msgOb.routingKey = message.routingkey();
					msgOb.headers = message.headers();
					{
						LOGI("Consume push message");
						std::lock_guard<std::mutex> lock(_mutex);
						messageQueue.push(msgOb);
						cvDataArrived.notify_all();
					}
				})
			.onCancelled([this](const std::string &consumer){
					LOGI("Consumer cancelled " + consumer);
					std::lock_guard<std::mutex> lock(_mutex);
					consumers.erase(std::remove_if(consumers.begin(), consumers.end(), [&consumer](std::string& s){return s == consumer;}));
				})
			.onError([this, &result](const char* message)
				{
					std::lock_guard<std::mutex> lock(_mutex);
					consumerError = message;
					LOGE("Consumer error: " + consumerError);
					if (result.empty()){
						connection->loopbreak(consumerError);
					}
				});
	}
	connection->loop();
	ctx.setStringResult(u16Converter.from_bytes(result));
}


void RabbitMQClient::basicConsumeMessageImpl(Biterp::CallContext& ctx) {
	checkConnection();
	{
		std::lock_guard<std::mutex> lock(_mutex);
		if (connection->readChannel() != consumeChannel){
			consumers.clear();
		}
		if (consumers.empty()) {
			throw Biterp::Error("No active consumers");
		}
	}
	ctx.skipParam();
	tVariant* outdata = ctx.skipParam();
	tVariant* outMessageTag = ctx.skipParam();
	int timeout = ctx.intParam();
	ctx.setEmptyResult(outdata);
	ctx.setIntResult(0, outMessageTag);
	{
		std::unique_lock<std::mutex> lock(_mutex);
		if (messageQueue.empty()){
			if (!consumerError.empty()){
				throw Biterp::Error(consumerError);
			}
			if (!cvDataArrived.wait_for(lock, std::chrono::milliseconds(timeout), [&] { return !messageQueue.empty(); })) {
				ctx.setBoolResult(false);
				return;
			}
			if (messageQueue.empty()) {
				throw Biterp::Error("Empty consume message");
			}
		}
		lastMessage = messageQueue.front();
		messageQueue.pop();
	}
	ctx.setStringResult(u16Converter.from_bytes(lastMessage.body), outdata);
	ctx.setIntResult(lastMessage.messageTag, outMessageTag);
	ctx.setBoolResult(true);
}

void RabbitMQClient::resetPublisherState() {
	{
		std::lock_guard<std::mutex> stateLock(_publishStateMutex);
		if (activePublishState) activePublishState->terminal = true;
		activePublishState.reset();
	}

	if (publisherChannelUncertain) {
		// Stop the connection event thread before destroying a channel with an unresolved confirm.
		connection.reset(nullptr);
		publisherChannel.reset(nullptr);
	}
	else {
		publisherChannel.reset(nullptr);
	}

	publisherConfirmReady = false;
	publisherChannelUncertain = false;
}


void RabbitMQClient::clear() {
	std::lock_guard<std::mutex> lock(_mutex);
	consumers.clear();
	std::queue<MessageObject> empty;
	messageQueue.swap(empty);
	cvDataArrived.notify_all();
}

void RabbitMQClient::basicCancelImpl(Biterp::CallContext& ctx) {
	checkConnection();
	clear();
}

void RabbitMQClient::basicAckImpl(Biterp::CallContext& ctx) {
	checkConnection();
	uint64_t tag = ctx.longParam();
	if (tag == 0) {
		throw Biterp::Error("Message tag cannot be empty!");
	}
	connection->readChannel()->ack(tag);
	std::this_thread::sleep_for(std::chrono::microseconds(10));
}

void RabbitMQClient::basicRejectImpl(Biterp::CallContext& ctx) {
	checkConnection();
	uint64_t tag = ctx.longParam();
	if (tag == 0) {
		throw Biterp::Error("Message tag cannot be empty!");
	}
	connection->readChannel()->reject(tag);
	std::this_thread::sleep_for(std::chrono::microseconds(10));
}

void RabbitMQClient::checkConnection() {
	if (!connection) {
		throw Biterp::Error("Connection is not established! Use the method Connect() first");
	}
}

void RabbitMQClient::sleepNativeImpl(Biterp::CallContext& ctx) {

	uint64_t amount = ctx.longParam();
	std::this_thread::sleep_for(std::chrono::milliseconds(amount));
}

AMQP::Table RabbitMQClient::headersFromJson(const std::string& propsJson, bool forConsume)
{
	AMQP::Table headers;
	if (!propsJson.length()) {
		return headers;
	}
	auto object = json::parse(propsJson);

	for (auto& it : object.items()) {
		auto& value = it.value();
		std::string name = it.key();
		if (value.is_boolean())
		{
			headers.set(name, value.get<bool>());
		}
		else if (value.is_number())
		{
			headers.set(name, value.get<int64_t>());
		}
		else if (forConsume && name == "x-stream-offset")
		{
			headers.set(name, AMQP::Timestamp(Utils::parseDateTime(value)));
		}
		else if (value.is_string())
		{
			headers.set(name, value.get<std::string>());
		}
		else
		{
			throw Biterp::Error("Unsupported json type for property " + name);
		}
	}
	return headers;
}

std::string RabbitMQClient::lastMessageHeaders() {
	AMQP::Table& headersTbl = lastMessage.headers;
	json hdr = json::object();
	for (const std::string& key : headersTbl.keys()) {
		const AMQP::Field& field = headersTbl.get(key);
		if (field.isBoolean()) {
			const AMQP::BooleanSet& boolField = dynamic_cast<const AMQP::BooleanSet&>(field);
			hdr[key] = (bool)boolField.get(0);
		}
		else if (field.isInteger()) {
			hdr[key] = (int64_t)field;
		}
		else if (field.isDecimal()) {
			hdr[key] = (double)field;
		}
		else if (field.isString()) {
			hdr[key] = (const std::string&)field;
		}
	}
	return hdr.dump();
}
